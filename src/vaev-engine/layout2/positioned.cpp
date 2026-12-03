export module Vaev.Engine:layout2.positioned;

import :layout2.layout;
import :layout2.sizing;
import :layout2.fragBuilder;

namespace Vaev::Layout2 {

// https://www.w3.org/TR/css-position-3/#resolving-insets
static InsetsAu _resolveInsets(Style::ComputedValues const& style, RectAu containingBlock, RectAu staticPositionRect) {
    auto const resolveInsetsForAxis = [](Opt<Au> start, Opt<Au> end, Style::Align align, Pair<Au> staticInsets) -> Pair<Au> {
        // If only one inset property in a given axis is auto, it is set to zero.
        if ((start and not end) or (not start and end))
            return {start.unwrapOr(0_au), end.unwrapOr(0_au)};

        // If both inset properties in a given axis are auto, then,
        // depending on the box’s self-alignment property in the relevant axis:

        // -> for self-start alignment or its equivalent
        if (oneOf(align, Style::Align::SELF_START, Style::Align::AUTO, Style::Align::NORMAL, Style::Align::STRETCH)) {
            // Set its start-edge inset property to the static position, and its end-edge inset property to zero.
            return {staticInsets.v0, 0_au};
        }

        // -> for self-end alignment or its equivalent
        if (align == Style::Align::SELF_END) {
            // Set its end-edge inset property to the static position, and its start-edge inset property to zero.
            return {0_au, staticInsets.v1};
        }

        // -> for center alignment
        else if (align == Style::Align::CENTER) {
            // Let start distance be the distance from the center of its static-position rectangle to the start edge of its
            // containing block, and end distance be the distance from the center of its static-position rectangle to the
            // end edge of its containing block. If start distance is less than or equal to end distance, then set the start-
            // edge inset property to zero, and set the end-edge inset property to (containing block size - 2 × |start
            // distance|); otherwise, set the end-edge inset property to zero and the start-edge inset property to
            // (containing block size - 2 × |end distance|).

            // NOTE: This is equivalent to minimum inseting of the containing block, such that the static rectangle is centered.

            if (staticInsets.v0 <= staticInsets.v1)
                return {0_au, staticInsets.v1 - staticInsets.v0};
            return {staticInsets.v0 - staticInsets.v1, 0_au};
        }

        logWarn("unsupported align on absolutily positioned element");
        return {0_au, 0_au};
    };

    auto const resolveInset = [](Style::BoxInset const& inset, Au percentageBasis) {
        return inset.visit(
            [](Keywords::Auto) -> Opt<Au> {
                return NONE;
            },
            [&](Style::PxPercent const& calc) -> Opt<Au> {
                return Some(Layout::resolve(calc, percentageBasis));
            }
        );
    };

    auto [left, right] = resolveInsetsForAxis(
        resolveInset(style.insets->start, containingBlock.width),
        resolveInset(style.insets->end, containingBlock.width),
        style.aligns.justifySelf,
        {
            staticPositionRect.start() - containingBlock.start(),
            containingBlock.end() - staticPositionRect.end(),
        }
    );

    auto [top, bottom] = resolveInsetsForAxis(
        resolveInset(style.insets->top, containingBlock.height),
        resolveInset(style.insets->bottom, containingBlock.height),
        style.aligns.justifySelf,
        {
            staticPositionRect.top() - containingBlock.top(),
            containingBlock.bottom() - staticPositionRect.bottom(),
        }
    );

    // TODO: Handle insets that would make the containing block negative.
    return InsetsAu{top, right, bottom, left};
}

bool _isAbsoluteAndFixedPositioningContainingBlock(Style::ComputedValues const& style) {
    // https://www.w3.org/TR/css-transforms-1/#transform-rendering
    // For elements whose layout is governed by the CSS box model, any value other than none for the transform property
    // also causes the element to establish a containing block for all descendants. Its padding box will be used to layout
    // for all of its absolute-position descendants, fixed-position descendants, and descendant fixed background attachments.
    if (style.transform->transform != Keywords::NONE) {
        return true;
    }

    // TODO: Implement interactions with filter-effects-* and css-transforms-2 when those will be implemented.
    return false;
}

// https://www.w3.org/TR/css-position-3/#absolute-positioning-containing-block
export bool isAbsolutePositioningContainingBlock(Style::ComputedValues const& style) {
    // NOTE: There is a helpful but non-normative article on MDN
    // https://developer.mozilla.org/en-US/docs/Web/CSS/Guides/Display/Containing_block#identifying_the_containing_block

    if (style.position != Keywords::STATIC) {
        return true;
    }

    if (_isAbsoluteAndFixedPositioningContainingBlock(style)) {
        return true;
    }

    return false;
}

// https://drafts.csswg.org/css-position-3/#def-cb
export RectAu containingBlockForAbsolutelyPositioned(Rc<Layout::Fragment> const& ancestor) {
    // The containing block is established by the nearest ancestor box that establishes an absolute positioning
    // containing block, in the following way:

    // -> If the ancestor is not an inline box,
    if (not ancestor->_box.content.is<Rc<Gfx::Prose>>()) {
        // the containing block is formed by the padding edge of the ancestor, unless otherwise specified
        // (for example, see CSS Grid Layout 1 §9.1 With a Grid Container as Containing Block).
        return ancestor->paddingBox();
    } else {
        // TODO
        return ancestor->paddingBox();
    }
}

// https://www.w3.org/TR/css-position-3/#abspos-layout
export Rc<Layout::Fragment> layoutAbsolutelyPositioned(Layout::Box& box, RectAu containingBlock, RectAu staticPositionRect) {
    auto const& style = *box.style;

    // Absolute positioning not only takes a box out of flow, but also lays it
    // out in its containing block (after the final sizeof the containing block
    // has been determined) according to the absolute positioning layout model:

    // 1. First, its inset-modified containing block is calculated, defining its available space.
    //    Because an absolutely positioned box does not affect the size of its containing block,
    //    its available space is always definite.
    auto insets = _resolveInsets(style, containingBlock, staticPositionRect);
    auto insetModifiedContainingBlock = containingBlock.shrink(insets);

    // 2. Next, its width and height are resolved against this definite available space, as its preferred
    //    size capped by its maximum size (if any), floored by its minimum size.
    //    Percentages, however, are resolved against the original containing block size.
    auto availableSpace = LogicalSize<AvailableSpace>{
        insetModifiedContainingBlock.width,
        insetModifiedContainingBlock.height,
    };

    auto metrics = computeMetrics(
        box,
        availableSpace,
        {
            Some(containingBlock.width),
            Some(containingBlock.height),
        }
    );

    Au inlinePreferredSize = metrics.size.inline_.unwrapOrElse([&] {
        // https://drafts.csswg.org/css-position-3/#abspos-auto-size
        // The automatic size of an absolutely positioned box is resolved against its inset-modified
        // containing block as follows:

        Au stretch = *stretchFitSize(
            box,
            Axis::INLINE,
            availableSpace.inline_,
            {
                Some(containingBlock.width),
                Some(containingBlock.height),
            },
            metrics.paddings.sum(Axis::INLINE) + metrics.borders.sum(Axis::INLINE)
        );

        auto neitherInsetsAuto = not style.insets->start.is<Keywords::Auto>() and not style.insets->end.is<Keywords::Auto>();

        // -> If its self-alignment property in the relevant axis is stretch and neither of
        //    its inset properties in that axis are auto
        // -> Or if it is normal and the box is non-replaced, not a table wrapper box,
        //    and has no auto inset in the relevant axis
        if (
            neitherInsetsAuto and (style.aligns.justifySelf == Style::Align::STRETCH or
                                   (style.aligns.justifySelf == Style::Align::NORMAL and
                                    not box.isReplaced() and
                                    not box.isTableWrapperBox()))
        ) {
            // Its automatic size is its stretch-fit size.
            return stretch;
        }

        // -> Otherwise
        //    Its automatic size is its fit-content size.
        auto intrinsics = intrinsicSizes(box);
        return clamp(stretch, intrinsics.minContentSize, intrinsics.maxContentSize);
    });

    auto inlineSize = clamp(
        inlinePreferredSize,
        metrics.minSize.inline_.unwrapOr(0_au),
        metrics.maxSize.inline_.unwrapOr(Limits<Au>::MAX)
    );

    Opt<Au> blockPreferredSize = metrics.size.block;
    if (not blockPreferredSize) {
        // https://drafts.csswg.org/css-position-3/#abspos-auto-size
        // The automatic size of an absolutely positioned box is resolved against its inset-modified
        // containing block as follows:

        auto neitherInsetsAuto = not style.insets->top.is<Keywords::Auto>() and not style.insets->bottom.is<Keywords::Auto>();

        // -> If its self-alignment property in the relevant axis is stretch and neither of
        //    its inset properties in that axis are auto
        // -> Or if it is normal and the box is non-replaced, not a table wrapper box,
        //    and has no auto inset in the relevant axis
        if (
            neitherInsetsAuto and (style.aligns.alignSelf == Style::Align::STRETCH or
                                   (style.aligns.alignSelf == Style::Align::NORMAL and
                                    not box.isReplaced() and
                                    not box.isTableWrapperBox()))
        ) {
            // Its automatic size is its stretch-fit size.
            blockPreferredSize = stretchFitSize(
                box,
                Axis::BLOCK,
                availableSpace.inline_,
                {
                    Some(containingBlock.width),
                    Some(containingBlock.height),
                },
                metrics.paddings.sum(Axis::BLOCK) + metrics.borders.sum(Axis::BLOCK)
            );
        }
    }

    auto blockSize = blockPreferredSize.map([&](Au size) {
        return clamp(
            size,
            metrics.minSize.inline_.unwrapOr(0_au),
            metrics.maxSize.inline_.unwrapOr(Limits<Au>::MAX)
        );
    });

    auto constraints = Constraints{
        .knownSize = {
            .inline_ = Some(inlineSize),
            .block = blockSize,
        },
        .containingBlock = {.inline_ = Some(containingBlock.width), .block = Some(containingBlock.height)},
        .availableSpace = availableSpace,

        // FIXME: Is this correct?
        .collapseMargins = false,
        .margins = {}
    };

    auto frag = layout(box, constraints).expect<Placed>().fragment;
    auto usedSize = frag->borderBox().size();

    // 3. Then, the value of any auto margins are calculated

    // https://www.w3.org/TR/css-position-3/#abspos-margins
    // If either inset property in the relevant axis is auto, then any auto margins resolve to zero.

    auto margins = InsetsAu{};

    margins.start = Layout::resolve(style.margin->start.unwrapOr<Style::PxPercent>(0_px), containingBlock.width);
    margins.end = Layout::resolve(style.margin->end.unwrapOr<Style::PxPercent>(0_px), containingBlock.width);
    margins.top = Layout::resolve(style.margin->top.unwrapOr<Style::PxPercent>(0_px), containingBlock.width);
    margins.bottom = Layout::resolve(style.margin->bottom.unwrapOr<Style::PxPercent>(0_px), containingBlock.width);

    // TODO
    // Otherwise, the remaining space is calculated as the size of its inset-modified containing block in the relevant axis
    // minus the box’s used size in the relevant axis, and this remaining space is divided among any auto margins in
    // the relevant axis. However, (all with respect to the writing mode of the containing block), if in the inline axis the
    // remaining space is negative and both margins are auto, the start margin resolves to zero and the end margin
    // receives the remaining space.

    // 4. Lastly, its margin box is aligned within the inset-modified containing block
    // TODO


    // FIXME: Really ugly fixup, remove asap.
    if (auto [it] = frag.is<Layout::BoxFragment>()) {
        it.metrics.position = insetModifiedContainingBlock.topStart();
        it.metrics.margin = margins;
        it._flags.set(Layout::Fragment::OUT_OF_FLOW);
    }

    return frag;
}

} // namespace Vaev::Layout2

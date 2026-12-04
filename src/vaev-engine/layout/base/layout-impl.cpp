module;

#include <karm/macros>

module Vaev.Engine;

import Karm.Core;
import Karm.Gfx;
import Karm.Logger;
import Karm.Math;
import :layout.block;
import :layout.flex;
import :layout.grid;
import :layout.inline_;
import :layout.positioned;
import :layout.replaced;
import :layout.table;
import :layout.values;
import :style.values;

namespace Vaev::Layout {

static Opt<Rc<FormatingContext>> _constructFormatingContext(Box& box) {
    auto display = box.style->display;

    if (box.isSvg() and not box.isSvgForeignObjectBox()) {
        return Some(constructSvgFormatingContext(box));
    } else if (box.isReplaced()) {
        return Some(constructReplacedFormatingContext(box));
    } else if (box.content.is<Rc<Gfx::Prose>>()) {
        return Some(constructInlineFormatingContext(box));
    } else if (
        display == Style::Display::FLOW or
        display == Style::Display::FLOW_ROOT or
        display == Style::Display::TABLE_CELL or
        display == Style::Display::TABLE_CAPTION or
        display == Style::Display::TABLE
    ) {
        return Some(constructBlockFormatingContext(box));
    } else if (display == Style::Display::FLEX) {
        return Some(constructFlexFormatingContext(box));
    } else if (display == Style::Display::GRID) {
        return Some(constructGridFormatingContext(box));
    } else if (display == Style::Display::TABLE_BOX) {
        return Some(constructTableFormatingContext(box));
    } else if (oneOf(display, Style::Display::RUBY_BASE, Style::Display::RUBY_TEXT, Style::Display::RUBY_BASE_CONTAINER, Style::Display::RUBY_TEXT_CONTAINER)) {
        // NOTE: no ruby FC yet, block it instead of skipping layout
        return Some(constructBlockFormatingContext(box));
    } else if (display == Style::Display::INTERNAL) {
        return NONE;
    } else {
        return Some(constructBlockFormatingContext(box));
    }
}

Output _dispatchFormatingContext(Box& box, Input input, usize startAt, Opt<usize> stopAt) {
    if (box.formatingContext == NONE) {
        box.formatingContext = _constructFormatingContext(box);
        if (box.formatingContext)
            box.formatingContext.expect()->build(box);
    }
    if (auto& [formatingContext] = box.formatingContext)
        return formatingContext->run(box, input, startAt, stopAt);
    return Output{};
}

InsetsAu computeMargins(Box& box, Vec2Au containingBlock) {
    // Boxes that make up a table do not have margins.
    if (box.style->display.isTableInternal())
        return {};

    InsetsAu res;
    auto margin = box.style->margin;

    res.top = Layout::resolve(margin->top, containingBlock.width);
    res.end = Layout::resolve(margin->end, containingBlock.width);
    res.bottom = Layout::resolve(margin->bottom, containingBlock.width);
    res.start = Layout::resolve(margin->start, containingBlock.width);

    return res;
}

// https://www.w3.org/TR/css-values-4/#snap-a-length-as-a-border-width
Au _snapLengthAsBorderWidth(Au v) {
    if (v < 1_au)
        return ceil(v);
    return floor(v);
}

InsetsAu computeBorders(Box const& box) {
    // NOTE: In borders collapse mode, we assume that the table box borders are 'transfered' to the cells
    if (box.style->display == Style::Display::TABLE_BOX and box.style->table->collapse == Keywords::COLLAPSE) {
        return InsetsAu{};
    }

    InsetsAu res;
    auto borders = box.style->borders;

    if (not oneOf(borders->top.style, Gfx::BorderStyle::NONE, Gfx::BorderStyle::HIDDEN))
        res.top = _snapLengthAsBorderWidth(Layout::resolve(borders->top.width));

    if (not oneOf(borders->end.style, Gfx::BorderStyle::NONE, Gfx::BorderStyle::HIDDEN))
        res.end = _snapLengthAsBorderWidth(Layout::resolve(borders->end.width));

    if (not oneOf(borders->bottom.style, Gfx::BorderStyle::NONE, Gfx::BorderStyle::HIDDEN))
        res.bottom = _snapLengthAsBorderWidth(Layout::resolve(borders->bottom.width));

    if (not oneOf(borders->start.style, Gfx::BorderStyle::NONE, Gfx::BorderStyle::HIDDEN))
        res.start = _snapLengthAsBorderWidth(Layout::resolve(borders->start.width));

    return res;
}

InsetsAu computePaddings(Box& box, Vec2Au containingBlock) {
    // In a table only table cell have padding
    if (box.style->display.isTableInternal() and box.style->display != Style::Display::TABLE_CELL)
        return {};

    InsetsAu res;
    auto padding = box.style->padding;

    res.top = Layout::resolve(padding->top, containingBlock.width);
    res.end = Layout::resolve(padding->end, containingBlock.width);
    res.bottom = Layout::resolve(padding->bottom, containingBlock.width);
    res.start = Layout::resolve(padding->start, containingBlock.width);

    return res;
}

Math::Radii<Au> computeRadii(Box& box, Vec2Au size) {
    auto radii = box.style->borders->radii;
    Math::Radii<Au> res;

    res.a = Layout::resolve(radii.a, size.height);
    res.b = Layout::resolve(radii.b, size.width);
    res.c = Layout::resolve(radii.c, size.width);
    res.d = Layout::resolve(radii.d, size.height);
    res.e = Layout::resolve(radii.e, size.height);
    res.f = Layout::resolve(radii.f, size.width);
    res.g = Layout::resolve(radii.g, size.width);
    res.h = Layout::resolve(radii.h, size.height);

    return res;
}

Vec2Au computeIntrinsicContentSize(Box& box, IntrinsicSize intrinsic, Opt<Au> capmin) {
    if (intrinsic == IntrinsicSize::AUTO) {
        panic("bad argument");
    }

    // NOTE: Intrinsic sizes don't depend on fragmentation, lay out into an infinite fragmentainer that never breaks.
    Fragmentainer fragmentainer;
    auto output = _dispatchFormatingContext(
        box,
        {
            .fragmentainer = Some<Fragmentainer&>(fragmentainer),
            .intrinsic = intrinsic,
            .knownSize = {NONE, NONE},
            .capmin = capmin,
        },
        0,
        NONE
    );

    return output.size;
}

Opt<Au> computeSpecifiedBorderBoxWidth(Box& box, Style::Size const& size, Vec2Au containingBlock, Au horizontalBorderBox, Opt<Au> capmin) {
    if (auto calc = size.is<Style::PxPercent>()) {
        auto specifiedWidth = Layout::resolve(*calc, containingBlock.x);
        if (box.style->boxSizing == Keywords::CONTENT_BOX) {
            specifiedWidth += horizontalBorderBox;
        }
        return Some(specifiedWidth);
    }

    if (size.is<Keywords::MinContent>()) {
        auto intrinsicSize = computeIntrinsicContentSize(box, IntrinsicSize::MIN_CONTENT, capmin);
        return Some(intrinsicSize.x + horizontalBorderBox);
    } else if (size.is<Keywords::MaxContent>()) {
        auto intrinsicSize = computeIntrinsicContentSize(box, IntrinsicSize::MAX_CONTENT, capmin);
        return Some(intrinsicSize.x + horizontalBorderBox);
    } else if (size.is<Keywords::FitContent>()) {
        auto minIntrinsicSize = computeIntrinsicContentSize(box, IntrinsicSize::MIN_CONTENT, capmin);
        auto maxIntrinsicSize = computeIntrinsicContentSize(box, IntrinsicSize::MAX_CONTENT, capmin);
        auto stretchIntrinsicSize = computeIntrinsicContentSize(box, IntrinsicSize::STRETCH_TO_FIT, capmin);

        return Some(clamp(stretchIntrinsicSize.x, minIntrinsicSize.x, maxIntrinsicSize.x) + horizontalBorderBox);
    } else if (size.is<Keywords::Auto>()) {
        return NONE;
    } else {
        logWarn("unknown specified size: {}", size);
        return Some(0_au);
    }
}

Opt<Au> computeSpecifiedBorderBoxHeight(Box& box, Style::Size const& size, Vec2Au containingBlock, Au verticalBorderBox) {
    if (auto calc = size.is<Style::PxPercent>()) {
        auto specifiedHeight = Layout::resolve(*calc, containingBlock.y);
        if (box.style->boxSizing == Keywords::CONTENT_BOX) {
            specifiedHeight += verticalBorderBox;
        }
        return Some(specifiedHeight);
    }

    if (size.is<Keywords::MinContent>()) {
        // https://drafts.csswg.org/css-sizing-3/#valdef-width-min-content
        // for a box’s block size, unless otherwise specified, this is equivalent to its automatic size.
        return NONE;
    } else if (size.is<Keywords::MaxContent>()) {
        // https://drafts.csswg.org/css-sizing-3/#valdef-width-max-content
        // for a box’s block size, unless otherwise specified, this is equivalent to its automatic size.
        return NONE;
    } else if (size.is<Keywords::FitContent>()) {
        // Since this depends on min/max content size, this is also unknown.
        return NONE;
    } else if (size.is<Keywords::Auto>()) {
        return NONE;
    } else {
        logWarn("unknown specified size: {}", size);
        return NONE;
    }
}

BoxMetrics computeBoxMetrics(Box& box, Vec2Au position, Vec2Au size, UsedSpacings const& usedSpacings) {
    return BoxMetrics{
        .padding = usedSpacings.padding,
        .borders = usedSpacings.borders,
        .outlineOffset = Layout::resolve(box.style->outline->offset),
        .outlineWidth = Layout::resolve(box.style->outline->width),
        .position = position - usedSpacings.borders.topStart() - usedSpacings.padding.topStart(),
        .borderSize = size + usedSpacings.borders.all() + usedSpacings.padding.all(),
        .margin = usedSpacings.margin,
        .radii = computeRadii(box, size + usedSpacings.borders.all() + usedSpacings.padding.all()),
    };
}

Opt<Rc<Fragment>> createBoxFragmentIfRequested(Box& box, Input input, Vec2Au size, Vec<Rc<Fragment>> children) {
    if (input.generateFragment) {
        auto boxMetrics = computeBoxMetrics(box, input.position, size, input.usedSpacings);
        return Some(makeRc<BoxFragment>(box, boxMetrics, std::move(children)));
    }

    return NONE;
}

static Res<None, Output> _shouldAbortFragmentingBeforeLayout(Fragmentainer& fc, Input input) {
    if (not fc.isDiscoveryMode())
        return Ok(NONE);

    if (not fc.acceptsFit(
            input.position.y,
            0_au,
            input.pendingVerticalSizes,
            input.atFragmentainerStart
        ))
        return Output{
            .fragment = NONE,
            .size = Vec2Au{0_au, 0_au},
            .completelyLaidOut = false,
            .breakpoint = Some(Breakpoint::overflow())
        };

    return Ok(NONE);
}

Output layoutContentBox(Box& box, Input input) {
    auto startAt = input.fragmentainer->allowBreak() ? input.breakpointTraverser.getStart().unwrapOr(0uz) : 0uz;
    auto stopAt = input.fragmentainer->allowBreak() and not input.fragmentainer->isDiscoveryMode() ? input.breakpointTraverser.getEnd() : NONE;
    try$(_shouldAbortFragmentingBeforeLayout(*input.fragmentainer, input));
    auto out = _dispatchFormatingContext(
        box, input, startAt, stopAt
    );

    Vec<Rc<PlaceholderFragment>> outOfFlowStash;

    if (input.generateFragment) {
        auto pending = std::move(out.outOfFlowStash);

        for (usize i = 0; i < pending.len(); ++i) {
            auto oofChild = pending[i];

            bool handleAsAbsoluteCb = oofChild->style().position == Keywords::ABSOLUTE and isAbsolutePositioningContainingBlock(*box.style);
            bool handleAsFixedCb = oofChild->style().position == Keywords::FIXED and isFixedPositioningContainingBlock(*box.style);

            if (handleAsAbsoluteCb or handleAsFixedCb) {
                auto containingBlock = RectAu{
                    {input.position.x, input.position.y},
                    out.size,
                };
                containingBlock = containingBlock.grow(input.usedSpacings.padding);

                auto childOutput = layoutAbsolutePositioned(input, oofChild->originatingBox(), containingBlock, oofChild->staticPosRect, input.pageNumber);
                auto childFragment = childOutput.fragment.expect();

                pending.pushBack(childOutput.outOfFlowStash);

                childFragment->flags().set(Fragment::OUT_OF_FLOW);

                oofChild->fragment = Some(childFragment);

                out.fragment.expect()->_children.pushBack(childFragment);
            } else {
                outOfFlowStash.pushBack(oofChild);
            }
        }
    }

    out.outOfFlowStash = std::move(outOfFlowStash);

    return out;
}

Input _adaptToContentBox(Input input, UsedSpacings const& usedSpacings) {
    auto borders = usedSpacings.borders;
    auto padding = usedSpacings.padding;

    input.knownSize.x = input.knownSize.x.map(
        [&](Au size) {
            return size - borders.horizontal() - padding.horizontal();
        }
    );

    input.knownSize.y = input.knownSize.y.map(
        [&](Au size) {
            return size - borders.vertical() - padding.vertical();
        }
    );
    input.position = input.position + borders.topStart() + padding.topStart();
    input.pendingVerticalSizes += borders.bottom + padding.bottom;

    return input;
}

Output layoutBorderBox(Box& box, Input input) {
    input = _adaptToContentBox(input, input.usedSpacings);
    auto output = layoutContentBox(box, input);
    output.size = output.size + input.usedSpacings.borders.all() + input.usedSpacings.padding.all();
    return output;
}

Output layoutRoot(Box& root, Input input) {
    UsedSpacings usedSpacings{
        .padding = computePaddings(root, input.containingBlock),
        .borders = computeBorders(root),
    };

    input.usedSpacings = usedSpacings;

    if (not input.knownSize.width)
        input.knownSize.width = computeSpecifiedBorderBoxWidth(
            root, root.style->sizing->width, input.containingBlock,
            usedSpacings.borders.horizontal() + usedSpacings.padding.horizontal()
        );

    if (not input.knownSize.height)
        input.knownSize.height = computeSpecifiedBorderBoxHeight(
            root, root.style->sizing->height, input.containingBlock,
            usedSpacings.borders.vertical() + usedSpacings.padding.vertical()
        );

    auto out = layoutBorderBox(root, input);

    if (input.generateFragment) {
        auto pending = std::move(out.outOfFlowStash);

        for (usize i = 0; i < pending.len(); ++i) {
            auto oofChild = pending[i];

            auto childOutput = layoutAbsolutePositioned(input, oofChild->originatingBox(), input.containingBlock, oofChild->staticPosRect, input.pageNumber);
            auto childFragment = childOutput.fragment.expect();

            pending.pushBack(childOutput.outOfFlowStash);

            childFragment->flags().set(Fragment::OUT_OF_FLOW);

            oofChild->fragment = Some(childFragment);

            out.fragment.expect()->_children.pushBack(childFragment);
        }
    }

    return out;
}

} // namespace Vaev::Layout

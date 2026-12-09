module;

#include <karm/macros>

module Vaev.Engine;

import :layout.box;

import :layout2.block;
import :layout.values;

namespace Vaev::Layout2 {

Metrics computeMetrics(Layout::Box const& box, LogicalSize<AvailableSpace> const& availableSpace, LogicalSize<Opt<Au>> const& containingBlock) {
    auto paddingLeft = Layout::resolve(
        box.style->padding->start,
        containingBlock.inline_.unwrapOr(0_au)
    );

    auto paddingRight = Layout::resolve(
        box.style->padding->end,
        containingBlock.inline_.unwrapOr(0_au)
    );

    auto paddingTop = Layout::resolve(
        box.style->padding->top,
        containingBlock.inline_.unwrapOr(0_au)
    );

    auto paddingBottom = Layout::resolve(
        box.style->padding->bottom,
        containingBlock.inline_.unwrapOr(0_au)
    );

    // FIXME: Implement writing-mode translation
    auto paddings = LogicalInsets{
        .inlineStart = paddingLeft,
        .inlineEnd = paddingRight,
        .blockStart = paddingTop,
        .blockEnd = paddingBottom,
    };

    // FIXME: Move the resolution of borders for computed values, this should just be a cast to Au.
    auto physicalBorders = Layout::computeBorders(box);

    // FIXME: Implement writing-mode translation
    auto borders = LogicalInsets{
        .inlineStart = physicalBorders.start,
        .inlineEnd = physicalBorders.end,
        .blockStart = physicalBorders.top,
        .blockEnd = physicalBorders.bottom,
    };

    // https://www.w3.org/TR/css-sizing-3/#sizing-values
    auto const _resolveSize = [&](auto const& inline_, auto const& block) {
        LogicalSize<Opt<Au>> size = {NONE, NONE};

        // FIXME: Intrinsic sizing.
        size.inline_ = inline_.visit(
            [&](Style::PxPercent const& calc) -> Opt<Au> {
                // FIXME: Handle empty containing block gracefully.
                auto resolved = Layout::resolve(calc, containingBlock.inline_.unwrapOr(0_au));
                if (box.style->boxSizing == Keywords::CONTENT_BOX) {
                    return Some(resolved + paddings.sum(Axis::INLINE) + borders.sum(Axis::INLINE));
                } else {
                    return Some(max(resolved, paddings.sum(Axis::INLINE) + borders.sum(Axis::INLINE)));
                }
            },
            [&](Keywords::Stretch) -> Opt<Au> {
                return stretchFitSize(
                    box,
                    Axis::INLINE,
                    availableSpace.inline_,
                    containingBlock,
                    paddings.sum(Axis::INLINE) + borders.sum(Axis::INLINE)
                );
            },
            [&](Keywords::MinContent) -> Opt<Au> {
                // Use the min-content size in the relevant axis; for a box’s block size,
                // unless otherwise specified, this is equivalent to its automatic size.
                return Some(intrinsicSizes(box).minContentSize);
            },
            [&](Keywords::MaxContent) -> Opt<Au> {
                // Use the max-content size in the relevant axis; for a box’s block size,
                // unless otherwise specified, this is equivalent to its automatic size.
                return Some(intrinsicSizes(box).maxContentSize);
            },
            [&](Keywords::FitContent) -> Opt<Au> {
                // Use the fit-content size in the relevant axis, i.e. min(max-content, max(min-content, stretch)).
                auto intrinsics = intrinsicSizes(box);
                auto stretch = try$(stretchFitSize(
                    box,
                    Axis::INLINE,
                    availableSpace.inline_,
                    containingBlock,
                    paddings.sum(Axis::INLINE) + borders.sum(Axis::INLINE)
                ));

                return Some(min(intrinsics.maxContentSize, max(intrinsics.minContentSize, stretch)));
            },
            [](auto const&) -> Opt<Au> {
                return NONE;
            }
        );

        // FIXME: Intrinsic sizing.
        size.block = block.visit(
            [&](Style::PxPercent const& calc) -> Opt<Au> {
                // FIXME: Handle empty containing block gracefully.
                auto resolved = Layout::resolve(calc, containingBlock.inline_.unwrapOr(0_au));
                if (box.style->boxSizing == Keywords::CONTENT_BOX) {
                    return Some(resolved + paddings.sum(Axis::BLOCK) + borders.sum(Axis::BLOCK));
                } else {
                    return Some(max(resolved, paddings.sum(Axis::BLOCK) + borders.sum(Axis::BLOCK)));
                }
            },
            [](auto const&) -> Opt<Au> {
                return NONE;
            }
        );

        return size;
    };

    // FIXME: Implement writing-mode translation
    LogicalSize<Opt<Au>> size = _resolveSize(box.style->sizing->width, box.style->sizing->height);
    LogicalSize<Opt<Au>> minSize = _resolveSize(box.style->sizing->minWidth, box.style->sizing->minHeight);
    LogicalSize<Opt<Au>> maxSize = _resolveSize(box.style->sizing->maxWidth, box.style->sizing->maxHeight);

    return Metrics{
        .borders = borders,
        .paddings = paddings,
        .size = size,
        .minSize = minSize,
        .maxSize = maxSize,
    };
}

IntrinsicSizes intrinsicSizes(Layout::Box const& box) {
    if (box.style->display == Style::Display::BLOCK) {
        return BlockFormattingContext{}.intrinsicSizes(box);
    } else {
        // TODO
        return BlockFormattingContext{}.intrinsicSizes(box);
    }
}

Output _dispatchLayout(Layout::Box& box, Input const& input) {
    if (box.style->display == Style::Display::BLOCK) {
        return BlockFormattingContext{}.run(box, input);
    } else {
        logWarn("falling back to bfc");
        return BlockFormattingContext{}.run(box, input);
    }
}

Output layout(Layout::Box& box, Constraints const& constraints, Opt<BreakOpportunity const&> breakOpportunity, Opt<BreakNode const&> breakTree) {
    auto input = Input{
        .constraints = constraints,
        .metrics = computeMetrics(box, constraints.availableSpace, constraints.containingBlock),
        .breakOpportunity = breakOpportunity,
        .breakTree = breakTree,
    };

    Output output = _dispatchLayout(box, input);

    if (auto placed = output.is<Placed>(); placed and (isAbsolutePositioningContainingBlock(*box.style))) {
        auto containingBlock = containingBlockForAbsolutelyPositioned(placed->fragment);

        for (auto& oof : placed->outOfFlowChildren) {
            auto frag = layoutAbsolutelyPositioned(oof.placeholder->_box, containingBlock, oof.staticPosition);
            placed->fragment->_children.pushBack(frag);
            oof.placeholder->fragment = Some(frag);
        }
    }

    return output;
}

Output layoutRoot(Layout::Box& box, Constraints const& constraints, Opt<BreakOpportunity const&> breakOpportunity, Opt<BreakNode const&> breakTree) {
    auto metrics = computeMetrics(box, constraints.availableSpace, constraints.containingBlock);

    auto input = Input{
        .constraints = constraints,
        .metrics = metrics,
        .breakOpportunity = breakOpportunity,
        .breakTree = breakTree,
    };

    Output output = _dispatchLayout(box, input);

    if (auto placed = output.is<Placed>()) {
        auto absPosContainingBlock = containingBlockForAbsolutelyPositioned(placed->fragment);

        for (auto& oof : placed->outOfFlowChildren) {
            auto frag = layoutAbsolutelyPositioned(oof.placeholder->_box, absPosContainingBlock, oof.staticPosition);
            placed->fragment->_children.pushBack(frag);
            oof.placeholder->fragment = Some(frag);
        }

        // NOTE: Ugly fixups on the fragment, fix when the legacy layout engine will be removed.
        {
            auto frag = placed->fragment;

            auto preferredMargins = resolveMargins(*box.style, constraints.containingBlock);

            auto inlineMargins = BlockFormattingContext::solveInlineMargins(
                Some(frag->borderBox().width),
                constraints.containingBlock.inline_.unwrapOr(0_au),
                preferredMargins.inlineStart,
                preferredMargins.inlineEnd
            );

            auto usedMargins = LogicalInsets{
                inlineMargins.x,
                inlineMargins.y,
                preferredMargins.blockStart.unwrapOr(0_au),
                preferredMargins.blockEnd.unwrapOr(0_au),
            };

            auto writingMode = box.style->writingMode;
            auto direction = box.style->direction;

            if (auto [boxFrag] = frag.is<Layout::BoxFragment>()) {
                boxFrag.metrics.position = Vec2Au{
                    usedMargins.inlineStart,
                    usedMargins.blockStart,
                };
                boxFrag.metrics.margin = usedMargins.toPhysical(writingMode, direction);
            }
        }
    }

    return output;
}

} // namespace Vaev::Layout2

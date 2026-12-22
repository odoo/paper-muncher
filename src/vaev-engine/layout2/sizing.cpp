export module Vaev.Engine:layout2.sizing;

import :style;
import :layout2.layout;

namespace Vaev::Layout2 {

struct IntrinsicContributions {
    Au min;
    Au max;
};

// https://www.w3.org/TR/css-sizing-3/#stretch-fit-sizing
export Opt<Au> stretchFitSize(Layout::Box const& box, Axis axis, AvailableSpace availableSpace, LogicalSize<Opt<Au>> containingBlock, Au paddingBorderSum) {
    // Stretch-fit sizing tries to set the box’s used size to the length necessary to make its principal box’s outer size as
    // close to filling the containing block as possible while still respecting the constraints imposed by
    // min-height/min-width/max-height/max-width.

    // If used in an axis where percentage sizes can resolve to a definite value
    if (containingBlock.get(axis) and availableSpace.is<Au>()) {
        // Sizes the margin box to fill the containing block exactly, treating auto margins as zero. (If this would make
        // the inner size negative, it instead sizes the margin box so that the inner size is zero.)

        auto resolver = Visitor{
            [&](Style::PxPercent const& calc) {
                return Layout::resolve(calc, containingBlock.inline_.unwrapOr(0_au));
            },
            [](Keywords::Auto) {
                return 0_au;
            }
        };

        // TODO: Writing mode
        auto marginSum = [&] {
            if (axis == Axis::INLINE)
                return box.style->margin->start.visit(resolver) + box.style->margin->end.visit(resolver);
            else
                return box.style->margin->top.visit(resolver) + box.style->margin->bottom.visit(resolver);
        }();

        return Some(max(paddingBorderSum, availableSpace.expect<Au>() - marginSum));

        // TODO
        // For in-flow block-level boxes that form an independent formatting context, use the space available to line
        // boxes (i.e. excluding floats) in place of the containing block’s inline size.

        // TODO
        // For in-flow block-level boxes when resolving the block axis size: if the ancestor element percentages resolve
        // against does not have a block-start border or padding and is not an independent formatting context, treat
        // the element’s block-start margin as zero for the purpose of calculating this size. Do the same for the block-
        // end margin, analogously.
    } else {
        // In a preferred size property, behaves as auto.
        // In a min size property, behaves as 0.
        // In a max size property,behaves as none.

        // NOTE: We let the caller provide its default.
        return NONE;
    }
}

// https://www.w3.org/TR/css-sizing-3/#contributions
export IntrinsicContributions intrinsicInlineContributions(Layout::Box const& box) {
    // https://www.w3.org/TR/css-sizing-3/#min-percentage-contribution
    // FIXME: Writing mode translation.

    auto paddingLeft = Layout::resolve(box.style->padding->start, NONE).unwrapOr(0_au);
    auto paddingRight = Layout::resolve(box.style->padding->end, NONE).unwrapOr(0_au);
    auto paddingInline = paddingLeft + paddingRight;

    auto borders = Layout::computeBorders(box);
    auto borderInline = borders.horizontal();

    auto marginVisitor = Visitor{
        [](Keywords::Auto) {
            return 0_au;
        },
        [](Style::PxPercent const& calc) {
            return Layout::resolve(calc, NONE).unwrapOr(0_au);
        }
    };

    auto marginInline = box.style->margin->start.visit(marginVisitor) + box.style->margin->end.visit(marginVisitor);

    Opt<Au> minInlineSize = Some(0_au);
    if (auto [calc] = box.style->sizing->minWidth.is<Style::PxPercent>()) {
        if (auto const [resolved] = Layout::resolve(calc, NONE)) {
            if (box.style->boxSizing == Keywords::CONTENT_BOX) {
                minInlineSize = Some(resolved + paddingInline + borderInline);
            } else {
                minInlineSize = Some(resolved);
            }
        } else {
            minInlineSize = NONE;
        }
    }

    Opt<Au> maxInlineSize = Some(Limits<Au>::MAX);
    if (auto [calc] = box.style->sizing->maxWidth.is<Style::PxPercent>()) {
        if (auto const [resolved] = Layout::resolve(calc, NONE)) {
            if (box.style->boxSizing == Keywords::CONTENT_BOX) {
                maxInlineSize = Some(resolved + paddingInline + borderInline);
            } else {
                maxInlineSize = Some(resolved);
            }
        } else {
            maxInlineSize = NONE;
        }
    }

    auto contributions = IntrinsicContributions{};

    if (auto [calc] = box.style->sizing->width.is<Style::PxPercent>()) {
        if (auto const [resolved] = Layout::resolve(calc, NONE)) {
            if (box.style->boxSizing == Keywords::CONTENT_BOX) {
                contributions.min = resolved + paddingInline + borderInline;
                contributions.max = contributions.min;
            } else {
                contributions.min = resolved;
                contributions.max = contributions.min;
            }
        } else {
            IntrinsicSizes sizes = intrinsicSizes(box);
            if (box.isReplaced()) {
                contributions.min = 0_au;
            } else {
                contributions.min = sizes.minContentSize;
            }
            contributions.max = sizes.maxContentSize;
        }
    } else {
        IntrinsicSizes sizes = intrinsicSizes(box);
        contributions.min = sizes.minContentSize;
        contributions.max = sizes.maxContentSize;
    }

    contributions.min = clamp(
        contributions.min,
        minInlineSize.unwrapOr(0_au),
        maxInlineSize.unwrapOr(box.isReplaced() ? 0_au : Limits<Au>::MAX)
    );

    contributions.max = clamp(
        contributions.max,
        minInlineSize.unwrapOr(0_au),
        maxInlineSize.unwrapOr(Limits<Au>::MAX)
    );

    contributions.min += marginInline;
    contributions.max += marginInline;

    return contributions;
}

export Style::Size const& logicalWidth(Style::ComputedValues const& style) {
    if (style.writingMode == Keywords::HORIZONTAL_TB) {
        return style.sizing->width;
    } else {
        return style.sizing->height;
    }
}

export Style::Size const& logicalHeight(Style::ComputedValues const& style) {
    if (style.writingMode == Keywords::HORIZONTAL_TB) {
        return style.sizing->height;
    } else {
        return style.sizing->width;
    }
}

struct ResolvedBorderSize {
    Opt<Au> size;
    bool definite;
};

export ResolvedBorderSize resolveSize(Layout::Box const& box, Constraints const& constraints, Metrics const& metrics, Axis axis) {
    if (auto known = constraints.knownSize.get(axis))
        return ResolvedBorderSize{known, constraints.knownSizeIsDefinite.get(axis)};

    auto minSize = metrics.minSize.get(axis).unwrapOr(0_au);
    auto maxSize = metrics.maxSize.get(axis).unwrapOr(Limits<Au>::MAX);

    if (auto const& [preferred] = metrics.size.inline_) {
        return ResolvedBorderSize{
            Some(clamp(preferred, minSize, maxSize)),
            true
        };
    }

    Opt<Au> stretch = stretchFitSize(
        box,
        axis,
        constraints.availableSpace.get(axis),
        constraints.containingBlock,
        metrics.paddings.sum(axis) + metrics.borders.sum(axis)
    );

    if (axis == Axis::INLINE) {
        Au autoSize = 0_au;
        if (constraints.inlineAutoSizeBehavior == AutoSizeBehavior::STRETCH_FIT) {
            autoSize = *stretch;
        } else {
            auto intrinsics = intrinsicSizes(box);
            autoSize = clamp(autoSize, intrinsics.minContentSize, intrinsics.maxContentSize);
        }

        return ResolvedBorderSize{
            Some(clamp(autoSize, minSize, maxSize)),
            true,
        };
    } else {
        if (constraints.blockAutoSizeBehavior == AutoSizeBehavior::STRETCH_FIT) {
            return ResolvedBorderSize{
                Some(clamp(stretch, minSize, maxSize)),
                true,
            };
        } else {
            return ResolvedBorderSize{NONE, false};
        }
    }
}

} // namespace Vaev::Layout2

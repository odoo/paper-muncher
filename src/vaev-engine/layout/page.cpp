module;

#include <karm/macros>

export module Vaev.Engine:layout.page;

import Karm.Core;
import Karm.Gfx;
import Karm.Math;

import :layout.base;
import :style.values;

namespace Vaev::Layout {

export enum struct Side {
    TOP,
    RIGHT,
    BOTTOM,
    LEFT,
};

// https://drafts.csswg.org/css-page/#variable-auto-margins
// https://drafts.csswg.org/css-page/#variable-mapping
export InsetsAu computeMarginsForPageMarginBox(Style::ComputedValues const& style, Axis variableDimension, Vec2Au containingBlock) {
    InsetsAu margins = {};

    auto resolveMargin = [](Style::Margin const& margin, Au percentBasis) -> Opt<Au> {
        return margin.visit(
            [](Keywords::Auto) -> Opt<Au> {
                return NONE;
            },
            [&](Style::PxPercent const& calc) -> Opt<Au> {
                return Some(Layout::resolve(calc, percentBasis));
            }
        );
    };

    if (variableDimension == Axis::INLINE) {
        // If the margin-left or margin-right property of any of the three boxes computes to auto,
        // the used value is zero.
        margins.start = resolveMargin(style.margin->start, containingBlock.width).unwrapOr(0_au);
        margins.end = resolveMargin(style.margin->end, containingBlock.width).unwrapOr(0_au);

        // FIXME: The margins in this axis should follow the margin equation of block.
        margins.top = resolveMargin(style.margin->top, containingBlock.height).unwrapOr(0_au);
        margins.bottom = resolveMargin(style.margin->end, containingBlock.height).unwrapOr(0_au);
    } else {
        margins.top = resolveMargin(style.margin->top, containingBlock.height).unwrapOr(0_au);
        margins.bottom = resolveMargin(style.margin->end, containingBlock.height).unwrapOr(0_au);

        // FIXME: The margins in this axis should follow the margin equation of block.
        margins.start = resolveMargin(style.margin->start, containingBlock.width).unwrapOr(0_au);
        margins.end = resolveMargin(style.margin->end, containingBlock.width).unwrapOr(0_au);
    }

    return margins;
}

export InsetsAu computeMarginsForPage(Style::ComputedValues const& style, Vec2Au containingBlock) {
    InsetsAu margins = {};

    auto resolveMargin = [](Style::Margin const& margin, Au percentBasis) -> Opt<Au> {
        return margin.visit(
            [](Keywords::Auto) -> Opt<Au> {
                return NONE;
            },
            [&](Style::PxPercent const& calc) -> Opt<Au> {
                return Some(Layout::resolve(calc, percentBasis));
            }
        );
    };

    // FIXME: The margins should follow the equation.
    // https://drafts.csswg.org/css-page/#page-properties
    // Percentage values on the margin and padding properties are relative to the dimensions of the containing
    // block. For right and left values, percentages are relative to the width of the containing block; for top and
    // bottom values, percentages are relative to the height of the containing block.
    margins.start = resolveMargin(style.margin->start, containingBlock.width).unwrapOr(0_au);
    margins.end = resolveMargin(style.margin->end, containingBlock.width).unwrapOr(0_au);
    margins.top = resolveMargin(style.margin->top, containingBlock.height).unwrapOr(0_au);
    margins.bottom = resolveMargin(style.margin->end, containingBlock.height).unwrapOr(0_au);

    return margins;
}

export InsetsAu computePaddingsInPageContext(Style::ComputedValues const& style, Vec2Au containingBlock) {
    // https://drafts.csswg.org/css-page/#page-properties
    // Percentage values on the margin and padding properties are relative to the dimensions of the containing
    // block. For right and left values, percentages are relative to the width of the containing block; for top and
    // bottom values, percentages are relative to the height of the containing block.
    return InsetsAu{
        Layout::resolve(style.padding->top, containingBlock.height),
        Layout::resolve(style.padding->end, containingBlock.width),
        Layout::resolve(style.padding->bottom, containingBlock.height),
        Layout::resolve(style.padding->start, containingBlock.width),
    };
}

// NOTE: This function is just a copy of computeBorders with the difference that it takes
//       the style instead of the box as the input. Should be removed when layout2 lands.
InsetsAu computeBordersInPageContext(Style::ComputedValues const& style) {
    InsetsAu res;

    if (not oneOf(style.borders->top.style, Gfx::BorderStyle::NONE, Gfx::BorderStyle::HIDDEN))
        res.top = Layout::resolve(style.borders->top.width);

    if (not oneOf(style.borders->end.style, Gfx::BorderStyle::NONE, Gfx::BorderStyle::HIDDEN))
        res.end = Layout::resolve(style.borders->end.width);

    if (not oneOf(style.borders->bottom.style, Gfx::BorderStyle::NONE, Gfx::BorderStyle::HIDDEN))
        res.bottom = Layout::resolve(style.borders->bottom.width);

    if (not oneOf(style.borders->start.style, Gfx::BorderStyle::NONE, Gfx::BorderStyle::HIDDEN))
        res.start = Layout::resolve(style.borders->start.width);

    return res;
}

export struct PageMarginBoxGroup {
    Opt<Box&> start;
    Opt<Box&> middle;
    Opt<Box&> end;
    Axis variableDimension;
};

export struct FlexibleMarginBoxInput {
    Au outerMinContentSize;
    Au outerMaxContentSize;
    Opt<Au> outerSpecifiedSize;
};

export struct MarginBoxMetrics {
    Vec2Au minContentSize;
    Vec2Au maxContentSize;
    UsedSpacings spacings;
    Math::Vec2<Opt<Au>> specifiedSize;

    static MarginBoxMetrics build(Box& box, Axis variableDimension, Vec2Au availableSpace) {
        auto spacings = UsedSpacings{
            .padding = computePaddingsInPageContext(*box.style, availableSpace),
            .borders = computeBordersInPageContext(*box.style),
            .margin = computeMarginsForPageMarginBox(*box.style, variableDimension, availableSpace),
        };

        Math::Vec2<Opt<Au>> specifiedSize;
        specifiedSize.width = computeSpecifiedBorderBoxWidth(
            box,
            box.style->sizing->width,
            availableSpace,
            spacings.padding.horizontal() + spacings.borders.horizontal()
        );

        specifiedSize.height = computeSpecifiedBorderBoxHeight(
            box,
            box.style->sizing->height,
            availableSpace,
            spacings.padding.vertical() + spacings.borders.vertical()
        );

        return MarginBoxMetrics{
            .minContentSize = computeIntrinsicContentSize(box, IntrinsicSize::MIN_CONTENT),
            .maxContentSize = computeIntrinsicContentSize(box, IntrinsicSize::MAX_CONTENT),
            .spacings = spacings,
            .specifiedSize = specifiedSize,
        };
    }

    FlexibleMarginBoxInput flexibleMarginBoxInput(Axis axis) {
        auto paddingBorderSum = sumInAxis(spacings.padding, axis) + sumInAxis(spacings.borders, axis);
        auto marginSum = sumInAxis(spacings.margin, axis);

        return FlexibleMarginBoxInput{
            .outerMinContentSize = along(minContentSize, axis) + paddingBorderSum + marginSum,
            .outerMaxContentSize = along(maxContentSize, axis) + paddingBorderSum + marginSum,
            .outerSpecifiedSize = along(specifiedSize, axis).map([&](Au x) {
                return x + marginSum;
            }),
        };
    }
};

Pair<Au> flexibleMarginBoxesOuterSizes(FlexibleMarginBoxInput a, FlexibleMarginBoxInput b, Au availableSpace) {
    if (a.outerSpecifiedSize and b.outerSpecifiedSize) {
        return {*a.outerSpecifiedSize, *b.outerSpecifiedSize};
    }

    // - If only one box has 'width: auto', its used width is resolved so that the sum of the
    //   outer widths equals available width.
    if (auto size = a.outerSpecifiedSize; size and not b.outerSpecifiedSize) {
        return {
            *size,
            availableSpace - *size
        };
    }
    if (auto size = b.outerSpecifiedSize; size and not a.outerSpecifiedSize) {
        return {
            *size,
            availableSpace - *size
        };
    }

    // If A and C both have 'width: auto', distribute the space to each box as follows

    auto distribute = [&](Au sizeA, Au sizeB, Au flexFactorA, Au flexFactorB) -> Pair<Au> {
        // In each case, both flex factors are assumed to be 1 if their sum is equal to zero.
        if (flexFactorA + flexFactorB == 0_au) {
            flexFactorA = 1_au;
            flexFactorB = 1_au;
        }

        auto flexSpace = availableSpace - (sizeA + sizeB);
        auto outerSizeOfA = sizeA + flexSpace * (flexFactorA / (flexFactorA + flexFactorB));

        return {
            outerSizeOfA,
            availableSpace - outerSizeOfA
        };
    };

    // 1. If the sum of the outer max-content widths is less than the available width,
    //    call that difference the flex space. Calculate each box’s flex factor as
    //    proportional to its outer max-content width, and set its used outer width to:
    //    max-content width + flex space × flex factor ÷ ∑flex factors
    if (a.outerMaxContentSize + b.outerMaxContentSize <= availableSpace) {
        return distribute(
            a.outerMaxContentSize,
            b.outerMaxContentSize,
            a.outerMaxContentSize,
            b.outerMaxContentSize
        );
    }

    // 2. Otherwise if the sum of the outer min-content widths is less than the available width,
    //    call that difference the flex space calculate each box’s flex factor as proportional
    //    to its max-content width minus min-content width, and set its used outer width to:
    //    min-content width + flex space × flex factor ÷ ∑flex factors
    if (a.outerMinContentSize + b.outerMinContentSize <= availableSpace) {
        return distribute(
            a.outerMinContentSize,
            b.outerMinContentSize,
            a.outerMaxContentSize - a.outerMinContentSize,
            b.outerMaxContentSize - b.outerMinContentSize
        );
    }

    // 3. Otherwise, calculate its outer size as in the previous case, but set each box’s flex
    //    factor as proportional to its outer min-content width.
    return distribute(
        a.outerMinContentSize,
        b.outerMinContentSize,
        a.outerMinContentSize,
        b.outerMinContentSize
    );
}

struct MarginBoxItem {
    Box& box;
    MarginBoxMetrics metrics;

    Vec2Au size;
    Vec2Au position;
};

void computeMarginBoxesVariableSizes(Array<Opt<MarginBoxItem&>, 3>& margins, Axis axis, Vec2Au availableSpace) {
    // If the middle box (B) is not generated, distribute the available width to A and C as follows:
    if (not margins[1]) {
        if (margins[0] and margins[2]) {
            auto outerSizes = flexibleMarginBoxesOuterSizes(
                margins[0]->metrics.flexibleMarginBoxInput(axis),
                margins[2]->metrics.flexibleMarginBoxInput(axis),
                along(availableSpace, axis)
            );

            along(margins[0]->size, axis) = outerSizes.v0 - sumInAxis(margins[0]->metrics.spacings.margin, axis);
            along(margins[2]->size, axis) = outerSizes.v1 - sumInAxis(margins[2]->metrics.spacings.margin, axis);
        }

        // - If only one box has 'width: auto', its used width is resolved so that the sum of the
        //   outer widths equals available width.
        else if (margins[0] and not margins[2]) {
            Au autoSize = along(availableSpace, axis) - sumInAxis(margins[0]->metrics.spacings.margin, axis);
            along(margins[0]->size, axis) = along(margins[0]->metrics.specifiedSize, axis).unwrapOr(autoSize);
        }
        else if (margins[2] and not margins[0]) {
            Au autoSize = along(availableSpace, axis) - sumInAxis(margins[2]->metrics.spacings.margin, axis);
            along(margins[2]->size, axis) = along(margins[2]->metrics.specifiedSize, axis).unwrapOr(autoSize);
        }
    }

    // If the middle box (B) is generated, determine the auto widths of A, B, and C as follows:
    else {
        // 1. First, resolve any auto width of the middle box (B): Assume there are two boxes, B and AC,
        //    where each of AC’s dimensions is double the maximum of A and C. (This preserves B’s centering.)
        //    Distribute the space to these two boxes (B and the imaginary AC) as described for A and C above.

        if (not margins[0] and not margins[1]) {
            Au autoSize = along(availableSpace, axis) - sumInAxis(margins[1]->metrics.spacings.margin, axis);
            along(margins[1]->size, axis) = along(margins[1]->metrics.specifiedSize, axis).unwrapOr(autoSize);
            return;
        }

        FlexibleMarginBoxInput imaginaryAC = {};
        if (margins[0] and margins[2]) {
            auto flexInputA = margins[0]->metrics.flexibleMarginBoxInput(axis);
            auto flexInputC = margins[2]->metrics.flexibleMarginBoxInput(axis);

            imaginaryAC.outerMinContentSize = max(
                flexInputA.outerMinContentSize,
                flexInputC.outerMinContentSize
            );

            imaginaryAC.outerMaxContentSize = max(
                flexInputA.outerMaxContentSize,
                flexInputC.outerMaxContentSize
            );

            if (flexInputA.outerSpecifiedSize and flexInputC.outerSpecifiedSize) {
                imaginaryAC.outerSpecifiedSize = Some(max(
                    *flexInputA.outerSpecifiedSize,
                    *flexInputC.outerSpecifiedSize
                ));
            } else if (flexInputA.outerSpecifiedSize and not flexInputC.outerSpecifiedSize) {
                imaginaryAC.outerSpecifiedSize = flexInputA.outerSpecifiedSize;
            } else if (not flexInputA.outerSpecifiedSize and flexInputC.outerSpecifiedSize) {
                imaginaryAC.outerSpecifiedSize = flexInputC.outerSpecifiedSize;
            }
        } else if (margins[0] and not margins[2]) {
            imaginaryAC = margins[0]->metrics.flexibleMarginBoxInput(axis);
        } else if (not margins[0] and margins[2]) {
            imaginaryAC = margins[2]->metrics.flexibleMarginBoxInput(axis);
        }

        auto outerSizes = flexibleMarginBoxesOuterSizes(
            margins[1]->metrics.flexibleMarginBoxInput(axis),
            imaginaryAC,
            along(availableSpace, axis)
        );

        along(margins[1]->size, axis) = outerSizes.v0 - sumInAxis(margins[1]->metrics.spacings.margin, axis);

        // 2. Then, resolve any auto widths of the side boxes (A and C) by setting that box’s outer width to
        //    (available width − used outer widths of B) ÷ 2

        Au autoSize = (along(availableSpace, axis) - outerSizes.v0) / 2;

        if (auto [a] = margins[0])
            along(a.size, axis) = along(a.metrics.specifiedSize, axis).unwrapOr(autoSize);

        if (auto [c] = margins[0])
            along(c.size, axis) = along(c.metrics.specifiedSize, axis).unwrapOr(autoSize);
    }
}

export Array<Opt<Rc<Fragment>>, 3> layoutPageMargingBoxGroup(PageMarginBoxGroup const& group, Vec2Au availableSpace) {
    auto items = PageMarginItems(group.start, group.middle, group.end);

    _computePageMarginItemsMetrics(items, group.variableDimension, availableSpace);
    _computePageMarginItemsVariableSize(items, group.variableDimension, availableSpace);

    // P P P

    // P A P

    // A A P
    // P A A
    // A P A

    auto fragmentainer = Fragmentainer{};
    for (auto& [item, i] : iter(items) | Index()) {
        if (not item)
            continue;

        Box& box = item->box;

        auto usedSpacings = UsedSpacings{
            .padding = computePaddingsInPageContext(*box.style, availableSpace),
            .borders = computeBordersInPageContext(*box.style),
            .margin = computeMarginsForPageMarginBox(*box.style, group.variableDimension, availableSpace),
        };

        // auto marginContent = containingBlock.shrink(usedSpacings.margin).shrink(usedSpacings.padding).shrink(usedSpacings.borders);

        auto marginOutput = Layout::layoutContentBox(
            box,
            {
                .fragmentainer = Some(fragmentainer),
                .generateFragment = true,
                .usedSpacings = usedSpacings,
                .knownSize = {
                    Some(item->size.width),
                    Some(item->size.height),
                },
                .position = item->position,
                // TODO: Investigate if those are correct.
                .availableSpace = availableSpace,
                .containingBlock = availableSpace,
                // .pageNumber = 0,
            }
        );
    }
}

//
// auto resolveMarginBoxAutoWidths(Opt<MarginBoxConstants const&> start, Opt<MarginBoxConstants const&> end) {
// }
//
// // https://drafts.csswg.org/css-page/#variable-auto-sizing
// Tuple<Au, Au, Au> resolveAutoWidthsForPageMargin(Opt<Au> start, Opt<Au> middle, Opt<Au> end, Au availableWidth) {
//     Au startWidth = 0_au;
//     Au middleWidth = 0_au;
//     Au endWidth = 0_au;
//
//     // If the middle box (B) is not generated, distribute the available width to A and C as follows:
//     if (not middle) {
//         // - If only one box has 'width: auto', its used width is resolved so that the sum of the
//         //   outer widths equals available width.
//         if (auto size = start; size and not end) {
//             startWidth = *size;
//         } else if (auto size = end; size and not start) {
//             endWidth = *size;
//         } else {
//         }
//     }
//
//     return {startWidth, middleWidth, endWidth};
// }

} // namespace Vaev::Layout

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

struct MarginBoxConstants {
    Vec2Au minContentSize;
    Vec2Au maxContentSize;
    Math::Vec2<Opt<Au>> specifiedSize;

    static MarginBoxConstants build(Box& box, Vec2Au containingBlock) {
        auto minContent = computeIntrinsicContentSize(box, IntrinsicSize::MIN_CONTENT);
        auto maxContent = computeIntrinsicContentSize(box, IntrinsicSize::MAX_CONTENT);

        Math::Vec2<Opt<Au>> specifiedSize = {};
        specifiedSize.width = box.style->sizing->width.visit(
            [&](Style::PxPercent const& calc) -> Opt<Au> {
                return Some(Layout::resolve(calc, containingBlock.width));
            },
            [](auto const&) -> Opt<Au> {
                return NONE;
            }
        );
        specifiedSize.height = box.style->sizing->height.visit(
            [&](Style::PxPercent const& calc) -> Opt<Au> {
                return Some(Layout::resolve(calc, containingBlock.height));
            },
            [](auto const&) -> Opt<Au> {
                return NONE;
            }
        );

        return MarginBoxConstants{
            .minContentSize = minContent,
            .maxContentSize = maxContent,
            .specifiedSize = specifiedSize
        };
    }
};

export struct PageMarginItem {
    Box& box;

    Math::Vec2<Opt<Au>> specifiedSize = {};

    Vec2Au size = {};
    Vec2Au position = {};
    UsedSpacings spacings = {};

    Opt<Vec2Au> _minContentSize = NONE;
    Opt<Vec2Au> _maxContentSize = NONE;

    Vec2Au minContentSize() {
        _minContentSize = Some(computeIntrinsicContentSize(box, IntrinsicSize::MIN_CONTENT));
        return *_minContentSize;
    }

    Vec2Au maxContentSize() {
        _maxContentSize = Some(computeIntrinsicContentSize(box, IntrinsicSize::MIN_CONTENT));
        return *_maxContentSize;
    }

    //
    // static PageMarginItem build(Box& box, Vec2Au containingBlock) {
    //     auto minContent = computeIntrinsicContentSize(box, IntrinsicSize::MIN_CONTENT);
    //     auto maxContent = computeIntrinsicContentSize(box, IntrinsicSize::MAX_CONTENT);
    //
    //     Math::Vec2<Opt<Au>> specifiedSize = {};
    //     specifiedSize.width = box.style->sizing->width.visit(
    //         [&](Style::PxPercent const& calc) -> Opt<Au> {
    //             return Some(Layout::resolve(calc, containingBlock.width));
    //         },
    //         [](auto const&) -> Opt<Au> {
    //             return NONE;
    //         }
    //     );
    //     specifiedSize.height = box.style->sizing->height.visit(
    //         [&](Style::PxPercent const& calc) -> Opt<Au> {
    //             return Some(Layout::resolve(calc, containingBlock.height));
    //         },
    //         [](auto const&) -> Opt<Au> {
    //             return NONE;
    //         }
    //     );
    //
    //     return PageMarginItem{
    //         .minContentSize = minContent,
    //         .maxContentSize = maxContent,
    //         .specifiedSize = specifiedSize
    //     };
    // }
};

union PageMarginItems {
    struct {
        Opt<PageMarginItem> a;
        Opt<PageMarginItem> b;
        Opt<PageMarginItem> c;
    };

    Array<Opt<PageMarginItem>, 3> all;

    PageMarginItems(Opt<Box&> a, Opt<Box&> b, Opt<Box&> c) {
        if (auto [box] = a)
            this->a = Some(PageMarginItem{box});

        if (auto [box] = b)
            this->b = Some(PageMarginItem{box});

        if (auto [box] = c)
            this->c = Some(PageMarginItem{box});
    }
};

void _computePageMarginItemsMetrics(PageMarginItems& items, Axis variableDimension, Vec2Au availableSpace) {
    for (auto& maybeItem : items.all) {
        if (auto& [item] = maybeItem) {
            item.spacings = UsedSpacings{
                .padding = computePaddingsInPageContext(*item.box.style, availableSpace),
                .borders = computeBordersInPageContext(*item.box.style),
                .margin = computeMarginsForPageMarginBox(*item.box.style, variableDimension, availableSpace),
            };

            item.specifiedSize.width = computeSpecifiedBorderBoxWidth(
                item.box,
                item.box.style->sizing->width,
                availableSpace,
                item.spacings.padding.horizontal() + item.spacings.borders.horizontal()
            );

            item.specifiedSize.height = computeSpecifiedBorderBoxHeight(
                item.box,
                item.box.style->sizing->height,
                availableSpace,
                item.spacings.padding.vertical() + item.spacings.borders.vertical()
            );
        }
    }
}

void _computePageMarginItemsVariableSize(PageMarginItems& items, Axis variableDimension, Vec2Au availableSpace) {
    auto varDim = [&](auto vec) {
        return axisComponent(vec, variableDimension);
    };

    auto availableSize = varDim(availableSpace);

    // If the middle box (B) is not generated, distribute the available width to A and C as follows:
    if (not items.b) {
        if (items.a and items.c) {
            Au marginsA = sumInAxis(items.a->spacings.margin, variableDimension);
            Au marginsC = sumInAxis(items.c->spacings.margin, variableDimension);

            auto sizeOfA = varDim(items.a->specifiedSize);
            auto sizeOfC = varDim(items.c->specifiedSize);

            if (sizeOfA and sizeOfC) {
                varDim(items.a->size) = *sizeOfA;
                varDim(items.c->size) = *sizeOfC;
            }

            // - If only one box has 'width: auto', its used width is resolved so that the sum of the
            //   outer widths equals available width.
            else if (sizeOfA and not sizeOfC) {
                varDim(items.a->size) = *sizeOfA;
                // NOSPEC: Clamp to avoid negative widths.
                varDim(items.c->size) = max(0_au, availableSize - (*sizeOfA + marginsA) - marginsC);
            } else if (sizeOfC and not sizeOfA) {
                // NOSPEC: Clamp to avoid negative widths.
                varDim(items.a->size) = max(0_au, availableSize - (*sizeOfC + marginsC) - marginsA);
                varDim(items.c->size) = *sizeOfC;
            }

            // If A and C both have 'width: auto', distribute the space to each box as follows
            else {
                auto sizeFlexible = [&](Au outerContentA, Au outerContentC, Au flexFactorA, Au flexFactorC) -> Pair<Au> {
                    // In each case, both flex factors are assumed to be 1 if their sum is equal to zero.
                    if (flexFactorA + flexFactorC == 0_au) {
                        flexFactorA = 1_au;
                        flexFactorC = 1_au;
                    }

                    auto flexSpace = availableSize - (outerContentA + outerContentC);
                    auto outerSizeOfA = outerContentA + flexSpace * (flexFactorA / (flexFactorA + flexFactorC));

                    return {
                        outerSizeOfA - marginsA,
                        availableSize - outerSizeOfA - marginsC,
                    };
                };

                // 1. If the sum of the outer max-content widths is less than the available width,
                //    call that difference the flex space. Calculate each box’s flex factor as
                //    proportional to its outer max-content width, and set its used outer width to:
                //    max-content width + flex space × flex factor ÷ ∑flex factors
                Au outerMaxContentSizeOfA = varDim(items.a->maxContentSize()) + marginsA;
                Au outerMaxContentSizeOfC = varDim(items.c->maxContentSize()) + marginsC;
                if (outerMaxContentSizeOfA + outerMaxContentSizeOfC <= availableSize) {
                    auto [usedSizeOfA, usedSizeOfC] = sizeFlexible(
                        outerMaxContentSizeOfA,
                        outerMaxContentSizeOfC,
                        outerMaxContentSizeOfA,
                        outerMaxContentSizeOfC
                    );
                    varDim(items.a->size) = usedSizeOfA;
                    varDim(items.c->size) = usedSizeOfC;
                } else {
                    // 2. Otherwise if the sum of the outer min-content widths is less than the available width,
                    //    call that difference the flex space calculate each box’s flex factor as proportional
                    //    to its max-content width minus min-content width, and set its used outer width to:
                    //    min-content width + flex space × flex factor ÷ ∑flex factors
                    Au outerMinContentSizeOfA = varDim(items.a->minContentSize()) + marginsA;
                    Au outerMinContentSizeOfC = varDim(items.c->minContentSize()) + marginsC;
                    if (outerMinContentSizeOfA + outerMinContentSizeOfC <= availableSize) {
                        auto [usedSizeOfA, usedSizeOfC] = sizeFlexible(
                            outerMinContentSizeOfA,
                            outerMinContentSizeOfC,
                            outerMaxContentSizeOfA - outerMinContentSizeOfA,
                            outerMaxContentSizeOfC - outerMinContentSizeOfC
                        );
                        varDim(items.a->size) = usedSizeOfA;
                        varDim(items.c->size) = usedSizeOfC;
                    }

                    // 3. Otherwise, calculate its outer size as in the previous case, but set each box’s flex
                    //    factor as proportional to its outer min-content width.
                    else {
                        auto [usedSizeOfA, usedSizeOfC] = sizeFlexible(
                            outerMinContentSizeOfA,
                            outerMinContentSizeOfC,
                            outerMinContentSizeOfA,
                            outerMinContentSizeOfC
                        );
                        varDim(items.a->size) = usedSizeOfA;
                        varDim(items.c->size) = usedSizeOfC;
                    }
                }
            }
        }

        // - If only one box has 'width: auto', its used width is resolved so that the sum of the
        //   outer widths equals available width.
        else if (items.a and not items.c) {
            Au autoSize = availableSize - sumInAxis(items.a->spacings.margin, variableDimension);
            varDim(items.a->size) = varDim(items.a->specifiedSize).unwrapOr(autoSize);
        } else if (items.c and not items.a) {
            Au autoSize = availableSize - sumInAxis(items.c->spacings.margin, variableDimension);
            varDim(items.c->size) = varDim(items.c->specifiedSize).unwrapOr(autoSize);
        }
    }

    // If the middle box (B) is generated, determine the auto widths of A, B, and C as follows:
    else {
        // 1. First, resolve any auto width of the middle box (B): Assume there are two boxes, B and AC,
        //    where each of AC’s dimensions is double the maximum of A and C. (This preserves B’s centering.)
        //    Distribute the space to these two boxes (B and the imaginary AC) as described for A and C above.
        items.b->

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

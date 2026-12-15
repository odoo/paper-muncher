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
export InsetsAu computeMarginsForPageMarginBox(Style::ComputedValues const& style, Side side, Vec2Au containingBlock) {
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

    if (oneOf(side, Side::TOP, Side::BOTTOM)) {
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

} // namespace Vaev::Layout

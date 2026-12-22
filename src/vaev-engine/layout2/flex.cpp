export module Vaev.Engine:layout2.flex;

import Karm.Logger;

import :layout2.layout;
import :layout2.box;
import :layout2.fragBuilder;
import :layout.layout;

namespace Vaev::Layout2 {

template <typename T>
struct FlexSize {
    T main;
    T cross;
};

enum struct FlexAxis {
    MAIN,
    CROSS
};

struct FlexItem {
    Layout::Box& box;
    FlexSize<Au> flexBaseSize = {};
    Au hypotheticalMainSize = {};
};


// https://www.w3.org/TR/css-flexbox-1/#box-model
Axis toLogicalAxis(FlexAxis axis, Style::ComputedValues const& style) {
    // Unlike block and inline layout, whose layout calculations are biased to the block and inline flow directions,
    // flex layout is biased to the flex directions. To make it easier to talk about flex layout, this section defines
    // a set of flex flow–relative terms. The flex-flow value and the writing mode determine how these terms map to physical
    // directions (top/right/bottom/left), axes (vertical/horizontal), and sizes (width/height).
    if (oneOf(style.flex->direction, Keywords::ROW, Keywords::ROW_REVERSE)) {
        return axis == FlexAxis::MAIN ? Axis::INLINE : Axis::BLOCK;
    } else {
        return axis == FlexAxis::MAIN ? Axis::BLOCK : Axis::INLINE;
    }
}

// https://www.w3.org/TR/css-flexbox-1/#box-model
FlexAxis toFlexAxis(Axis axis, Style::ComputedValues const& style) {
    // Unlike block and inline layout, whose layout calculations are biased to the block and inline flow directions,
    // flex layout is biased to the flex directions. To make it easier to talk about flex layout, this section defines
    // a set of flex flow–relative terms. The flex-flow value and the writing mode determine how these terms map to physical
    // directions (top/right/bottom/left), axes (vertical/horizontal), and sizes (width/height).
    if (oneOf(style.flex->direction, Keywords::ROW, Keywords::ROW_REVERSE)) {
        return axis == Axis::INLINE ? FlexAxis::MAIN : FlexAxis::CROSS;
    } else {
        return axis == Axis::INLINE ? FlexAxis::CROSS : FlexAxis::MAIN;
    }
}

export struct FlexFormattingContext {
    // https://www.w3.org/TR/css-flexbox-1/#algo-available
    static AvailableSpace determineAvailableSpaceForFlexItems(Style::ComputedValues const& style, FlexAxis axis, LogicalSize<AvailableSpace> availableSpace, Metrics const& metrics) {
        auto targetAxis = toLogicalAxis(axis, style);

        // if that dimension of the flex container’s content box is a definite size, use that;
        // if that dimension of the flex container is being sized under a min or max-content constraint, the available
        // space in that dimension is that constraint;
        if (auto [definite] = metrics.size.get(targetAxis)) {
            return definite - metrics.borders.sum(targetAxis) - metrics.paddings.sum(targetAxis);
        }

        // otherwise, subtract the flex container’s margin, border, and padding from the space available to the flex
        // container in that dimension and use that value.
        return availableSpace.get(targetAxis).visit(
            [&](Au definite) {
                auto margin = metrics.margins.map([](Opt<Au> x) -> Au {
                    return x.unwrapOr(0_au);
                });
                return definite - margin.sum(targetAxis) - metrics.borders.sum(targetAxis) - metrics.paddings.sum(targetAxis);
            },
            [](auto const& other) {
                return other;
            }
        );
    }

    // https://www.w3.org/TR/css-flexbox-1/#algo-main-item
    static void determineFlexBaseSizeAndHypotheticalMainSize(FlexItem& item, Axis mainAxis, Opt<Au> flexContainerInnerMainSize, Constraints const& constraints) {
        Opt<Au> flexBaseSize = NONE;

        // A. If the item has a definite used flex basis, that’s the flex base size.
        // TODO: stretch, min-content, max-content, fit-content
        if (auto definite = item.box.style->flex->basis.is<Style::PxPercent>; definite) {
            // https://www.w3.org/TR/css-flexbox-1/#flex-basis-property
            // Percentages:	relative to the flex container’s inner main size
            flexBaseSize = Layout::resolve(*definite, flexContainerInnerMainSize);
        }

        // TODO:
        // If the flex item has ...
        // a preferred aspect ratio,
        // a used flex basis of content, and
        // a definite cross size,
        // then the flex base size is calculated from its used cross size and the flex item’s aspect ratio.

        // C. If the used flex basis is content or depends on its available space, and the flex container is being sized
        //    under a min-content or max-content constraint (e.g. when performing automatic table layout [CSS2]),
        //    size the item under that constraint. The flex base size is the item’s resulting main size.
        if (not flexBaseSize) {
            auto availableSpace = constraints.availableSpace.get(mainAxis);
            auto inlineMinMax = intrinsicSizes(item.box);

            if (availableSpace == MIN_CONTENT) {
                flexBaseSize = Some(inlineMinMax.minContentSize);
            } else if (availableSpace == MAX_CONTENT) {
                flexBaseSize = Some(inlineMinMax.maxContentSize);
            }
        }
        // if (not flexBaseSize and not constraints.availableSpace.get(mainAxis).is<Au>())
    }

    Output run(Layout::Box& box, Input const& input) {
        auto const& [constraints, metrics, opportunity, continuation] = input;

        auto flexContainerSize = FlexSize{
            .main = resolveSize(box, constraints, metrics, Axis::INLINE),
            .cross = resolveSize(box, constraints, metrics, Axis::BLOCK),
        };

        // 1. Generate anonymous flex items as described in §4 Flex Items.
        Vec<FlexItem> flexItems = {box.children().len()};
        for (auto& child : box.children()) {
            flexItems.pushBack(FlexItem{child});
        }

        // 2. Determine the available main and cross space for the flex items.
        auto availableSpaceForFlexItems = FlexSize{
            .main = determineAvailableSpaceForFlexItems(*box.style, FlexAxis::MAIN, constraints.availableSpace, metrics),
            .cross = determineAvailableSpaceForFlexItems(*box.style, FlexAxis::CROSS, constraints.availableSpace, metrics),
        };

        // 3. Determine the flex base size and hypothetical main size of each item:
        Opt<Au> flexContainerInnerMainSize = NONE;
        if (auto main = flexContainerSize.main.size; main and flexContainerSize.main.definite) {
            auto mainAxis = toLogicalAxis(FlexAxis::MAIN, *box.style);
            flexContainerInnerMainSize = Some(*flexContainerSize.main.size - metrics.borders.sum(mainAxis) - metrics.paddings.sum(mainAxis));
        }

        for (auto& item : flexItems) {
            determineFlexBaseSizeAndHypotheticalMainSize(item, flexContainerInnerMainSize);
        }
    }
};

} // namespace Vaev::Layout2

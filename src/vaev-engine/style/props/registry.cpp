export module Vaev.Engine:style.props.registry;

import Karm.Core;

import :style.props.align;
import :style.props.background;
import :style.props.base;
import :style.props.baseline;
import :style.props.border;
import :style.props.breaks;
import :style.props.counter;
import :style.props.display;
import :style.props.flex;
import :style.props.floats;
import :style.props.fonts;
import :style.props.list;
import :style.props.margin;
import :style.props.multicol;
import :style.props.outline;
import :style.props.overflow;
import :style.props.padding;
import :style.props.page;
import :style.props.positioned;
import :style.props.sizing;
import :style.props.svg;
import :style.props.table;
import :style.props.text;
import :style.props.transform;
import :style.props.visibility;
import :style.props.writing;

using namespace Karm;

namespace Vaev::Style {

export RegisteredPropertySet const& defaultRegistry() {
    static RegisteredPropertySet registry = [] {
        RegisteredPropertySet registry;
        // Align
        registry.registerProperty<AlignContentProperty>();
        registry.registerProperty<JustifyContentProperty>();
        registry.registerProperty<JustifySelfProperty>();
        registry.registerProperty<AlignSelfProperty>();
        registry.registerProperty<JustifyItemsProperty>();
        registry.registerProperty<AlignItemsProperty>();

        // Gaps
        registry.registerProperty<RowGapProperty>();
        registry.registerProperty<ColumnGapProperty>();

        // Baseline
        registry.registerProperty<DominantBaselineProperty>();
        registry.registerProperty<BaselineSourceProperty>();
        registry.registerProperty<AlignmentBaselineProperty>();
        registry.registerProperty<BaselineShiftProperty>();
        registry.registerProperty<VerticalAlignProperty>();

        // Background
        registry.registerProperty<BackgroundAttachmentProperty>();
        registry.registerProperty<BackgroundColorProperty>();
        registry.registerProperty<BackgroundImageProperty>();
        registry.registerProperty<BackgroundPositionProperty>();
        registry.registerProperty<BackgroundRepeatProperty>();
        registry.registerProperty<BackgroundProperty>();
        registry.registerProperty<ColorProperty>();
        registry.registerProperty<DisplayProperty>();
        registry.registerProperty<TableLayoutProperty>();
        registry.registerProperty<CaptionSideProperty>();
        registry.registerProperty<BoxShadowProperty>();

        // Transform
        registry.registerProperty<TransformOriginProperty>();
        registry.registerProperty<TransformBoxProperty>();
        registry.registerProperty<TransformProperty>();

        // Visibility
        registry.registerProperty<VisibilityProperty>();

        // Borders – Colors
        registry.registerProperty<BorderTopColorProperty>();
        registry.registerProperty<BorderRightColorProperty>();
        registry.registerProperty<BorderBottomColorProperty>();
        registry.registerProperty<BorderLeftColorProperty>();
        registry.registerProperty<BorderColorProperty>();

        // Borders – Widths
        registry.registerProperty<BorderTopWidthProperty>();
        registry.registerProperty<BorderRightWidthProperty>();
        registry.registerProperty<BorderBottomWidthProperty>();
        registry.registerProperty<BorderLeftWidthProperty>();

        // Borders – Styles
        registry.registerProperty<BorderStyleProperty>();
        registry.registerProperty<BorderTopStyleProperty>();
        registry.registerProperty<BorderRightStyleProperty>();
        registry.registerProperty<BorderBottomStyleProperty>();
        registry.registerProperty<BorderLeftStyleProperty>();

        // Borders – Radius
        registry.registerProperty<BorderTopRightRadiusProperty>();
        registry.registerProperty<BorderTopLeftRadiusProperty>();
        registry.registerProperty<BorderBottomRightRadiusProperty>();
        registry.registerProperty<BorderBottomLeftRadiusProperty>();
        registry.registerProperty<BorderRadiusProperty>();

        // Borders – Shorthand
        registry.registerProperty<BorderTopProperty>();
        registry.registerProperty<BorderRightProperty>();
        registry.registerProperty<BorderBottomProperty>();
        registry.registerProperty<BorderLeftProperty>();
        registry.registerProperty<BorderProperty>();

        registry.registerProperty<BorderWidthProperty>();

        // Borders – Logical
        registry.registerProperty<BorderBlockStartColorProperty>();
        registry.registerProperty<BorderBlockEndColorProperty>();
        registry.registerProperty<BorderBlockColorProperty>();
        registry.registerProperty<BorderBlockStartStyleProperty>();
        registry.registerProperty<BorderBlockEndStyleProperty>();
        registry.registerProperty<BorderBlockStyleProperty>();
        registry.registerProperty<BorderBlockStartWidthProperty>();
        registry.registerProperty<BorderBlockEndWidthProperty>();
        registry.registerProperty<BorderBlockWidthProperty>();
        registry.registerProperty<BorderBlockStartProperty>();
        registry.registerProperty<BorderBlockEndProperty>();
        registry.registerProperty<BorderBlockProperty>();
        registry.registerProperty<BorderInlineStartColorProperty>();
        registry.registerProperty<BorderInlineEndColorProperty>();
        registry.registerProperty<BorderInlineColorProperty>();
        registry.registerProperty<BorderInlineStartStyleProperty>();
        registry.registerProperty<BorderInlineEndStyleProperty>();
        registry.registerProperty<BorderInlineStyleProperty>();
        registry.registerProperty<BorderInlineStartWidthProperty>();
        registry.registerProperty<BorderInlineEndWidthProperty>();
        registry.registerProperty<BorderInlineWidthProperty>();
        registry.registerProperty<BorderInlineStartProperty>();
        registry.registerProperty<BorderInlineEndProperty>();
        registry.registerProperty<BorderInlineProperty>();
        registry.registerProperty<BorderStartStartRadiusProperty>();
        registry.registerProperty<BorderStartEndRadiusProperty>();
        registry.registerProperty<BorderEndStartRadiusProperty>();
        registry.registerProperty<BorderEndEndRadiusProperty>();

        // Table Borders
        registry.registerProperty<BorderCollapseProperty>();
        registry.registerProperty<BorderSpacingProperty>();

        // Clip
        registry.registerProperty<ClipPathProperty>();

        // Content
        registry.registerProperty<ContentProperty>();

        // Breaks
        registry.registerProperty<BreakAfterProperty>();
        registry.registerProperty<BreakBeforeProperty>();
        registry.registerProperty<BreakInsideProperty>();
        registry.registerProperty<PageBreakAfterProperty>();
        registry.registerProperty<PageBreakBeforeProperty>();
        registry.registerProperty<PageBreakInsideProperty>();

        // Flex
        registry.registerProperty<FlexBasisProperty>();
        registry.registerProperty<FlexDirectionProperty>();
        registry.registerProperty<FlexGrowProperty>();
        registry.registerProperty<FlexShrinkProperty>();
        registry.registerProperty<FlexWrapProperty>();
        registry.registerProperty<FlexFlowProperty>();
        registry.registerProperty<FlexProperty>();

        // Float & Clear
        registry.registerProperty<FloatProperty>();
        registry.registerProperty<ClearProperty>();

        // Font
        registry.registerProperty<FontFamilyProperty>();
        registry.registerProperty<FontWeightProperty>();
        registry.registerProperty<FontWidthProperty>();

        registry.registerProperty<FontStyleProperty>();
        registry.registerProperty<FontSizeProperty>();
        registry.registerProperty<FontProperty>();

        // Line
        registry.registerProperty<LineHeightProperty>();

        // Margin
        registry.registerProperty<MarginTopProperty>();
        registry.registerProperty<MarginRightProperty>();
        registry.registerProperty<MarginBottomProperty>();
        registry.registerProperty<MarginLeftProperty>();
        registry.registerProperty<MarginProperty>();

        registry.registerProperty<MarginInlineStartProperty>();
        registry.registerProperty<MarginInlineEndProperty>();
        registry.registerProperty<MarginInlineProperty>();

        registry.registerProperty<MarginBlockStartProperty>();
        registry.registerProperty<MarginBlockEndProperty>();
        registry.registerProperty<MarginBlockProperty>();

        // Outline
        registry.registerProperty<OutlineProperty>();
        registry.registerProperty<OutlineColorProperty>();
        registry.registerProperty<OutlineOffsetProperty>();
        registry.registerProperty<OutlineStyleProperty>();
        registry.registerProperty<OutlineWidthProperty>();

        // Overflow
        registry.registerProperty<OverflowXProperty>();
        registry.registerProperty<OverflowYProperty>();
        registry.registerProperty<OverflowBlockProperty>();
        registry.registerProperty<OverflowInlineProperty>();
        registry.registerProperty<OverflowProperty>();

        registry.registerProperty<OpacityProperty>();

        // Padding
        registry.registerProperty<PaddingTopProperty>();
        registry.registerProperty<PaddingRightProperty>();
        registry.registerProperty<PaddingBottomProperty>();
        registry.registerProperty<PaddingLeftProperty>();
        registry.registerProperty<PaddingInlineStartProperty>();
        registry.registerProperty<PaddingInlineEndProperty>();
        registry.registerProperty<PaddingInlineProperty>();
        registry.registerProperty<PaddingBlockStartProperty>();
        registry.registerProperty<PaddingBlockEndProperty>();
        registry.registerProperty<PaddingBlockProperty>();
        registry.registerProperty<PaddingProperty>();

        // Positioning
        registry.registerProperty<PositionProperty>();
        registry.registerProperty<TopProperty>();
        registry.registerProperty<RightProperty>();
        registry.registerProperty<BottomProperty>();
        registry.registerProperty<LeftProperty>();

        // Sizing
        registry.registerProperty<BoxSizingProperty>();
        registry.registerProperty<WidthProperty>();
        registry.registerProperty<HeightProperty>();
        registry.registerProperty<MinWidthProperty>();
        registry.registerProperty<MinHeightProperty>();
        registry.registerProperty<MaxWidthProperty>();
        registry.registerProperty<MaxHeightProperty>();

        // Text
        registry.registerProperty<TextAlignProperty>();
        registry.registerProperty<TextTransformProperty>();
        registry.registerProperty<WhiteSpaceProperty>();

        // ZIndex
        registry.registerProperty<ZIndexProperty>();

        // SVG
        registry.registerProperty<SvgXProperty>();
        registry.registerProperty<SvgYProperty>();
        registry.registerProperty<SvgCXProperty>();
        registry.registerProperty<SvgCYProperty>();
        registry.registerProperty<SvgRProperty>();
        registry.registerProperty<SvgRxProperty>();
        registry.registerProperty<SvgRyProperty>();
        registry.registerProperty<SvgFillProperty>();
        registry.registerProperty<SvgDProperty>();
        registry.registerProperty<SvgStrokeProperty>();
        registry.registerProperty<SvgStrokeOpacityProperty>();
        registry.registerProperty<SvgViewBoxProperty>();
        registry.registerProperty<FillOpacityProperty>();
        registry.registerProperty<StrokeWidthProperty>();

        // Counter
        registry.registerProperty<CounterResetProperty>();
        registry.registerProperty<CounterIncrementProperty>();
        registry.registerProperty<CounterSetProperty>();

        // List
        registry.registerProperty<ListStyleImageProperty>();
        registry.registerProperty<ListStyleTypeProperty>();
        registry.registerProperty<ListStylePositionProperty>();
        registry.registerProperty<ListStyleProperty>();
        registry.registerProperty<MarkerSideProperty>();

        // Writing
        registry.registerProperty<WritingModeProperty>();
        registry.registerProperty<DirectionProperty>();

        // Multi-column
        registry.registerProperty<ColumnWidthProperty>();
        registry.registerProperty<ColumnHeightProperty>();
        registry.registerProperty<ColumnCountProperty>();
        registry.registerProperty<ColumnsProperty>();

        // Page
        registry.registerProperty<SizeProperty>();

        return registry;
    }();

    return registry;
}

} // namespace Vaev::Style

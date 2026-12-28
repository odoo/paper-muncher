module;

#include <karm/macros>

export module Vaev.Engine:layout.flex;

import Karm.Logger;
import Karm.Math;

import :layout.layout;
import :layout.positioned;
import :layout.values;
import :style.values;

namespace Vaev::Layout {

static bool _isRowOriented(Style::FlexDirection direction) {
    return direction == Keywords::ROW or
           direction == Keywords::ROW_REVERSE;
}

static bool _isReverse(Style::FlexDirection direction) {
    return direction == Keywords::ROW_REVERSE or
           direction == Keywords::COLUMN_REVERSE;
}

// FIXME: refrain from saving this on every flex item/line to decrease their sizes
struct FlexAxis {
    bool isRowOriented;

    FlexAxis(bool isRowOriented) : isRowOriented(isRowOriented) {}

    template <typename T>
    T& mainAxis(Math::Vec2<T>& value) const {
        return isRowOriented ? value.x : value.y;
    }

    template <typename T>
    T mainAxis(Math::Vec2<T> const& value) const {
        return isRowOriented ? value.x : value.y;
    }

    template <typename T>
    T& crossAxis(Math::Vec2<T>& value) const {
        return isRowOriented ? value.y : value.x;
    }

    template <typename T>
    T crossAxis(Math::Vec2<T> const& value) const {
        return isRowOriented ? value.y : value.x;
    }

    template <typename T>
    T mainAxis(Math::Insets<T> const& value) const {
        return isRowOriented ? value.horizontal() : value.vertical();
    }

    template <typename T>
    T& startMainAxis(Math::Insets<T>& value) const {
        return isRowOriented ? value.start : value.top;
    }

    template <typename T>
    T startMainAxis(Math::Insets<T> const& value) const {
        return isRowOriented ? value.start : value.top;
    }

    template <typename T>
    T& startCrossAxis(Math::Insets<T>& value) const {
        return isRowOriented ? value.top : value.start;
    }

    template <typename T>
    T startCrossAxis(Math::Insets<T> const& value) const {
        return isRowOriented ? value.top : value.start;
    }

    template <typename T>
    T& endMainAxis(Math::Insets<T>& value) const {
        return isRowOriented ? value.end : value.bottom;
    }

    template <typename T>
    T endMainAxis(Math::Insets<T> const& value) const {
        return isRowOriented ? value.end : value.bottom;
    }

    template <typename T>
    T& endCrossAxis(Math::Insets<T>& value) const {
        return isRowOriented ? value.bottom : value.end;
    }

    template <typename T>
    T endCrossAxis(Math::Insets<T> const& value) const {
        return isRowOriented ? value.bottom : value.end;
    }

    template <typename T>
    T crossAxis(Math::Insets<T> value) const {
        return isRowOriented ? value.vertical() : value.horizontal();
    }

    Style::Size const& mainAxis(Style::ComputedValues const& style) const {
        return isRowOriented ? style.sizing->width : style.sizing->height;
    }

    Style::Size const& crossAxis(Style::ComputedValues const& style) const {
        return isRowOriented ? style.sizing->height : style.sizing->width;
    }

    Style::MaxSize const& maxMainAxis(Style::ComputedValues const& style) const {
        return isRowOriented ? style.sizing->maxWidth : style.sizing->maxHeight;
    }

    Vec2Au extractMainAxisAndFillOther(Vec2Au base, Au other) const {
        if (isRowOriented) {
            return {base.x, other};
        } else {
            return {other, base.y};
        }
    }

    Math::Vec2<Opt<Au>> extractMainAxisAndFillOptOther(Vec2Au base, Opt<Au> other = NONE) const {
        if (isRowOriented) {
            return {Some(base.x), other};
        } else {
            return {other, Some(base.y)};
        }
    }

    template <typename T>
    Math::Vec2<T> buildPair(T main, T cross) const {
        if (isRowOriented) {
            return {main, cross};
        } else {
            return {cross, main};
        }
    }

    Math::Vec2<Opt<Au>> buildOptPairWithMainAndOther(Au mainValue, Opt<Au> other = NONE) const {
        if (isRowOriented) {
            return {Some(mainValue), other};
        } else {
            return {other, Some(mainValue)};
        }
    }
};

struct FlexItem {
    Box* box;
    Style::FlexBasis basis;
    f64 grow;
    f64 shrink;
    FlexAxis fa;

    Math::Insets<Au> borders;
    Math::Insets<Au> padding;
    Vec2Au usedSize;
    Math::Insets<Opt<Au>> margin;

    // position relative to its flex line
    Vec2Au position;

    Au flexBaseSize, hypoMainSize;

    Vec2Au speculativeSize;
    InsetsAu speculativeMargin;

    Vec2Au minContentSize, maxContentSize;

    // TODO: only implementing borders after border-box is finished
    // InsetsAu borders;

    FlexItem(Input const& input, Box& box, bool isRowOriented, Vec2Au containingBlock)
        : box(&box), basis(box.style->flex->basis), grow(box.style->flex->grow), shrink(box.style->flex->shrink), fa(isRowOriented),
          borders(computeBorders(box)), padding(computePaddings(box, containingBlock)) {
        // FIXME: check if really needed
        speculateValues(Input{
            .fragmentainer = input.fragmentainer,
            .containingBlock = containingBlock,
        });
        // TODO: not always we will need min/max content sizes,
        //       this can be lazy computed for performance gains
        computeContentSizes();
    }

    InsetsAu resolvedMargin() {
        return {
            margin.top.unwrapOr(speculativeMargin.top),
            margin.end.unwrapOr(speculativeMargin.end),
            margin.bottom.unwrapOr(speculativeMargin.bottom),
            margin.start.unwrapOr(speculativeMargin.start),
        };
    }

    void computeContentSizes() {
        minContentSize = computeIntrinsicContentSize(
                             *box,
                             IntrinsicSize::MIN_CONTENT
                         ) +
                         padding.all() + borders.all();
        maxContentSize = computeIntrinsicContentSize(
                             *box,
                             IntrinsicSize::MAX_CONTENT
                         ) +
                         padding.all() + borders.all();
    }

    enum OuterPosition {
        START_CROSS,
        START_MAIN,
        END_MAIN,
        END_CROSS,
        BOTH_MAIN,
        BOTH_CROSS
    };

    Au getMargin(OuterPosition position) const {
        // FIXME: when should we consider borders and when we shouldnt?

        switch (position) {
        case START_CROSS:
            return fa.startCrossAxis(margin).unwrapOr(fa.startCrossAxis(speculativeMargin));

        case START_MAIN:
            return fa.startMainAxis(margin).unwrapOr(fa.startMainAxis(speculativeMargin));

        case END_MAIN:
            return fa.endMainAxis(margin).unwrapOr(fa.endMainAxis(speculativeMargin));

        case END_CROSS:
            return fa.endCrossAxis(margin).unwrapOr(fa.endCrossAxis(speculativeMargin));

        case BOTH_MAIN:
            return fa.startMainAxis(margin).unwrapOr(fa.startMainAxis(speculativeMargin)) +
                   fa.endMainAxis(margin).unwrapOr(fa.endMainAxis(speculativeMargin));

        case BOTH_CROSS:
            return fa.startCrossAxis(margin).unwrapOr(fa.startCrossAxis(speculativeMargin)) +
                   fa.endCrossAxis(margin).unwrapOr(fa.endCrossAxis(speculativeMargin));
        }
    }

    bool hasAnyCrossMarginAuto() const {
        return (fa.startCrossAxis(*box->style->margin).is<Keywords::Auto>()) or
               (fa.endCrossAxis(*box->style->margin).is<Keywords::Auto>());
    }

    Au getScaledFlexShrinkFactor() const {
        return flexBaseSize * shrink;
    }

    void speculateValues(Input input) {
        speculativeMargin = computeMargins(
            *box,
            input.containingBlock
        );

        if (not input.knownSize.width)
            input.knownSize.width = computeSpecifiedBorderBoxWidth(
                *box, box->style->sizing->width, input.containingBlock,
                borders.horizontal() + padding.horizontal()
            );

        if (not input.knownSize.height)
            input.knownSize.height = computeSpecifiedBorderBoxHeight(
                *box, box->style->sizing->height, input.containingBlock,
                borders.vertical() + padding.vertical()
            );

        input.usedSpacings = UsedSpacings{
            .padding = padding,
            .borders = borders,
        };

        speculativeSize = layoutBorderBox(*box, input).size;
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-flex-basis-auto
    void computeFlexBaseSize(Opt<Au> mainContainerSize, IntrinsicSize containerSizing) {
        // A NONE return here indicates a CONTENT case for the flex basis
        auto getDefiniteFlexBasisSize = [](Style::FlexBasis const& basis, FlexAxis& fa, Box* box) -> Opt<Style::PxPercent> {
            if (basis.is<Keywords::Content>())
                return NONE;

            // from now on flex basis is width

            if (auto definite = basis.is<Style::PxPercent>())
                return Some(*definite);

            if (not fa.mainAxis(*box->style).is<Style::PxPercent>())
                return NONE;

            // TODO: solve definite values also min and max content

            return Some(fa.mainAxis(*box->style).expect<Style::PxPercent>());
        };

        if (auto const& [flexBasisDefiniteSize] = getDefiniteFlexBasisSize(basis, fa, box)) {
            // https://developer.mozilla.org/en-US/docs/Web/CSS/flex-basis#width
            // SPEC: If the flex container's size is indefinite, the used value for flex-basis is content.
            if (not isPurePercentage(flexBasisDefiniteSize) or mainContainerSize) {
                flexBaseSize = Layout::resolve(flexBasisDefiniteSize, mainContainerSize.unwrapOr(0_au));

                if (box->style->boxSizing == Keywords::CONTENT_BOX) {
                    flexBaseSize +=
                        fa.isRowOriented
                            ? borders.horizontal() + padding.horizontal()
                            : borders.vertical() + padding.vertical();
                }
                return;
            }
        }

        if (isMinMaxIntrinsicSize(containerSizing)) {
            flexBaseSize = fa.mainAxis(
                containerSizing == IntrinsicSize::MIN_CONTENT
                    ? minContentSize
                    : maxContentSize
            );
            return;
        }

        // TODO:
        //  https://www.w3.org/TR/css-flexbox-1/#algo-main-item
        //  - intrinsic aspect ratio case
        //  - what does it mean: "depends on its available space"?
        flexBaseSize = fa.mainAxis(maxContentSize);
    }

    void computeHypotheticalMainSize(Vec2Au containerSize) {
        auto [minSize, maxSize] = getMinMaxPrefferedSize(fa.isRowOriented, containerSize);
        hypoMainSize = clamp(
            flexBaseSize,
            minSize,
            maxSize
        );
    }

    // https://www.w3.org/TR/css-flexbox-1/#min-size-auto
    Au getMinAutoPrefMainSize(Vec2Au containerSize) const {
        Opt<Au> definiteMaxMainSize;
        auto maxMainSize = fa.maxMainAxis(*box->style);
        if (auto maxMainSizeCalc = maxMainSize.is<Style::PxPercent>()) {
            definiteMaxMainSize = Some(Layout::resolve(*maxMainSizeCalc, fa.mainAxis(containerSize)));
        }

        Au contentSizeSuggestion = fa.mainAxis(minContentSize);
        // TODO: clamped by cross size if there is an aspect ratio
        if (definiteMaxMainSize)
            contentSizeSuggestion = min(contentSizeSuggestion, definiteMaxMainSize.expect());

        auto mainAxis = fa.mainAxis(*box->style);
        if (auto mainAxisCalc = mainAxis.is<Style::PxPercent>()) {
            Au specifiedSizeSuggestion = Layout::resolve(
                *mainAxisCalc,
                fa.mainAxis(containerSize)
            );

            if (definiteMaxMainSize)
                specifiedSizeSuggestion = min(specifiedSizeSuggestion, definiteMaxMainSize.expect());

            return min(contentSizeSuggestion, specifiedSizeSuggestion);
            // TODO: else if(aspect ratio)
        } else {
            return contentSizeSuggestion;
        }
    }

    Pair<Au> getMinMaxPrefferedSize(bool isWidth, Vec2Au containerSize) const {
        Style::Size const& minSizeToResolve = isWidth ? box->style->sizing->minWidth : box->style->sizing->minHeight;
        Style::MaxSize const& maxSizeToResolve = isWidth ? box->style->sizing->maxWidth : box->style->sizing->maxHeight;

        auto visitor = Visitor{
            [&](Style::PxPercent const& v) {
                return Layout::resolve(
                    v,
                    isWidth
                        ? containerSize.x
                        : containerSize.y
                );
            },
            [&](Keywords::Stretch const&) {
                logWarn("not implemented");
                return 0_au;
            },
            [&](Keywords::MinContent const&) {
                return isWidth ? minContentSize.x : minContentSize.y;
            },
            [&](Keywords::MaxContent const&) {
                return isWidth ? maxContentSize.x : maxContentSize.y;
            },
            [&](Keywords::FitContent const&) {
                logWarn("not implemented");
                return 0_au;
            },
            [&](Keywords::Auto const&) {
                // used cross min sizes are resolved to 0 whereas main sizes have specific method
                return isWidth == fa.isRowOriented
                           ? getMinAutoPrefMainSize(containerSize)
                           : 0_au;
            },
            [&](Keywords::None const&) {
                return Limits<Au>::MAX;
            }
        };

        return {
            minSizeToResolve.visit(visitor),
            maxSizeToResolve.visit(visitor),
        };
    }

    // https://www.w3.org/TR/css-flexbox-1/#intrinsic-item-contributions
    Au getMainSizeMinMaxContentContribution(bool isMin, Vec2Au containerSize) {
        Au contentContribution = fa.mainAxis(isMin ? minContentSize : maxContentSize) + getMargin(BOTH_MAIN);

        auto mainAxis = fa.mainAxis(*box->style);
        if (auto mainAxisCalc = mainAxis.is<Style::PxPercent>()) {
            contentContribution = max(
                contentContribution,
                Layout::resolve(
                    *mainAxisCalc,
                    fa.mainAxis(containerSize)
                ) + getMargin(BOTH_MAIN)
            );
        } else if (fa.mainAxis(*box->style).is<Keywords::MinContent>()) {
            contentContribution = max(
                contentContribution,
                fa.mainAxis(minContentSize) + getMargin(BOTH_MAIN)
            );
        } else if (fa.mainAxis(*box->style).is<Keywords::Auto>() and not isMin) {
            contentContribution = max(contentContribution, fa.mainAxis(speculativeSize));
            // contentContribution = max(contentContribution, fa.mainAxis(speculativeSize) + getMargin(BOTH_MAIN));
        }

        if (grow == 0)
            contentContribution = min(contentContribution, flexBaseSize);

        if (shrink == 0)
            contentContribution = max(contentContribution, flexBaseSize);

        auto [minSize, maxSize] = getMinMaxPrefferedSize(fa.isRowOriented, containerSize);
        return clamp(
            contentContribution,
            minSize,
            maxSize
        );
    }

    // NOTE: not present in spec
    Au getCrossSizeMinMaxContentContribution(bool isMin, Vec2Au containerSize) {
        Au contentContribution =
            fa.crossAxis(
                isMin
                    ? minContentSize
                    : maxContentSize
            );

        auto crossAxis = fa.crossAxis(*box->style);
        if (auto crossAxisCalc = crossAxis.is<Style::PxPercent>()) {
            contentContribution = max(
                contentContribution,
                Layout::resolve(
                    *crossAxisCalc,
                    fa.crossAxis(containerSize)
                )
            );
        }

        // NOTE: The min and max sizes don't include the margins.
        auto [minSize, maxSize] = getMinMaxPrefferedSize(not fa.isRowOriented, containerSize);
        return clamp(
                   contentContribution,
                   minSize,
                   maxSize
               ) +
               getMargin(BOTH_CROSS);
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-align-items-flex-start
    void alignCrossFlexStart() {
        if (not hasAnyCrossMarginAuto()) {
            fa.crossAxis(position) = getMargin(START_CROSS);
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-align-items-flex-end
    void alignCrossFlexEnd(Au lineCrossSize) {
        if (not hasAnyCrossMarginAuto()) {
            fa.crossAxis(position) =
                lineCrossSize -
                fa.crossAxis(usedSize) -
                getMargin(END_CROSS);
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-align-items-center
    void alignCrossCenter(Au lineCrossSize) {
        if (not hasAnyCrossMarginAuto()) {
            Au startOfBlock =
                (lineCrossSize -
                 fa.crossAxis(usedSize) -
                 getMargin(BOTH_CROSS)) /
                2;
            fa.crossAxis(position) = startOfBlock + getMargin(START_CROSS);
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-align-items-stretch
    void alignCrossStretch() {
        if (
            fa.crossAxis(*box->style).is<Keywords::Auto>() and
            not hasAnyCrossMarginAuto()
        ) {
            // Do nothing.
            // Used size based on stretch will be computed later
            // due to https://www.w3.org/TR/css-flexbox-1/#algo-stretch
        }

        fa.crossAxis(position) = getMargin(START_CROSS);
    }

    // https://www.w3.org/TR/css-flexbox-1/#align-items-property
    void alignItem(Au lineCrossSize, Style::Align::Keywords parentAlignItems) {
        auto align = box->style->aligns.alignSelf.keyword;

        // https://www.w3.org/TR/css-flexbox-1/#valdef-align-items-auto
        if (align == Style::Align::AUTO)
            align = parentAlignItems;

        // https://drafts.csswg.org/css-align-3/#align-flex
        // normal Behavior: Behaves as stretch.
        if (align == Style::Align::NORMAL)
            align = Style::Align::STRETCH;

        switch (align) {
        case Style::Align::FLEX_END:
            alignCrossFlexEnd(lineCrossSize);
            return;

        case Style::Align::CENTER:
            alignCrossCenter(lineCrossSize);
            return;

        case Style::Align::FIRST_BASELINE:
            // https://www.w3.org/TR/css-flexbox-1/#valdef-align-items-baseline
            // TODO: complex case, ignoring for now
            return;

        case Style::Align::STRETCH:
            alignCrossStretch();
            return;

        default:
        case Style::Align::FLEX_START:
            alignCrossFlexStart();
            return;
        }
    }
};

struct FlexLine {
    MutSlice<FlexItem> items;
    Au crossSize;
    FlexAxis fa;
    Vec2Au position;

    FlexLine(MutSlice<FlexItem> items, bool isRowOriented)
        : items(items), crossSize(0), fa(isRowOriented) {}

    // https://www.w3.org/TR/css-flexbox-1/#valdef-justify-content-flex-start
    void alignMainFlexStart() {
        Au currPositionMainAxis{0};
        for (auto& flexItem : items) {
            fa.mainAxis(flexItem.position) =
                currPositionMainAxis + flexItem.getMargin(FlexItem::START_MAIN);
            currPositionMainAxis +=
                fa.mainAxis(flexItem.usedSize) + flexItem.getMargin(FlexItem::BOTH_MAIN);
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-justify-content-flex-end
    void alignMainFlexEnd(Au mainSize, Au occupiedSize) {
        Au currPositionMainAxis{mainSize - occupiedSize};
        for (auto& flexItem : items) {
            fa.mainAxis(flexItem.position) =
                currPositionMainAxis + flexItem.getMargin(FlexItem::START_MAIN);
            currPositionMainAxis +=
                fa.mainAxis(flexItem.usedSize) + flexItem.getMargin(FlexItem::BOTH_MAIN);
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-justify-content-space-around
    void alignMainSpaceAround(Au mainSize, Au occupiedSize) {
        Au gapSize = (mainSize - occupiedSize) / items.len();

        Au currPositionMainAxis{gapSize / 2_au};
        for (auto& flexItem : items) {
            fa.mainAxis(flexItem.position) =
                currPositionMainAxis + flexItem.getMargin(FlexItem::START_MAIN);
            currPositionMainAxis +=
                fa.mainAxis(flexItem.usedSize) + flexItem.getMargin(FlexItem::BOTH_MAIN) + gapSize;
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-justify-content-space-between
    void alignMainSpaceBetween(Au mainSize, Au occupiedSize) {
        Au gapSize = (mainSize - occupiedSize) / (items.len() - 1);

        Au currPositionMainAxis{0};
        for (auto& flexItem : items) {
            fa.mainAxis(flexItem.position) =
                currPositionMainAxis + flexItem.getMargin(FlexItem::START_MAIN);
            currPositionMainAxis +=
                fa.mainAxis(flexItem.usedSize) + flexItem.getMargin(FlexItem::BOTH_MAIN) + gapSize;
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#valdef-justify-content-center
    void alignMainCenter(Au mainSize, Au occupiedSize) {
        Au currPositionMainAxis{(mainSize - occupiedSize) / 2_au};
        for (auto& flexItem : items) {
            fa.mainAxis(flexItem.position) =
                currPositionMainAxis + flexItem.getMargin(FlexItem::START_MAIN);
            currPositionMainAxis +=
                fa.mainAxis(flexItem.usedSize) + flexItem.getMargin(FlexItem::BOTH_MAIN);
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#justify-content-property
    void justifyContent(Style::Align::Keywords justifyContent, Au mainSize, Au occupiedSize) {
        switch (justifyContent) {
        case Style::Align::SPACE_AROUND:
            if (occupiedSize > mainSize or items.len() == 1)
                alignMainCenter(mainSize, occupiedSize);
            else
                alignMainSpaceAround(mainSize, occupiedSize);
            break;

        case Style::Align::CENTER:
            alignMainCenter(mainSize, occupiedSize);
            break;

        case Style::Align::FLEX_END:
            alignMainFlexEnd(mainSize, occupiedSize);
            break;

        case Style::Align::SPACE_BETWEEN:
            if (occupiedSize > mainSize or items.len() == 1)
                alignMainFlexStart();
            else
                alignMainSpaceBetween(mainSize, occupiedSize);
            break;

        case Style::Align::FLEX_START:
        default:
            alignMainFlexStart();
            break;
        }
    }
};

struct FlexFormatingContext : FormatingContext {
    Style::FlexDirection _direction;
    Style::FlexWrap _wrap;
    FlexAxis fa{_isRowOriented(_direction)};

    // https://www.w3.org/TR/css-flexbox-1/#layout-algorithm
    FlexFormatingContext(Style::FlexDirection direction, Style::FlexWrap wrap)
        : _direction(direction), _wrap(wrap) {}

    // XX. MARK: Sizing cache -------------------------------------------------

    struct SizingCacheKey {
        bool generateFragment;
        IntrinsicSize intrinsic;
        Math::Vec2<Opt<Au>> knownSize;
        Vec2Au availableSpace;
        Vec2Au containingBlock;

        SizingCacheKey(Input const& input)
            : generateFragment(input.generateFragment),
              intrinsic(input.intrinsic),
              knownSize(input.knownSize),
              availableSpace(input.availableSpace),
              containingBlock(input.containingBlock) {}

        bool operator==(SizingCacheKey const&) const = default;
    };

    Opt<SizingCacheKey> _lastSizing = NONE;

    // XX. MARK: Generate flex items ----------------------------------
    Vec<FlexItem> _items = {};

    void _generateFlexItems(Input input, Box& box, Vec2Au containingBlock) {
        // NOTE: we assume all children are non-absolute positioned for fast mem allocation
        _items.ensure(box.children().len());
        for (auto& c : box.children()) {
            // FIXME:
            // Look for running position should be called at flexline generation.
            // Here it could register multiple time the same box.
            lookForRunningPosition(input, c);

            // https://www.w3.org/TR/css-flexbox-1/#flex-containers
            // float and clear do not create floating or clearance of flex item,
            // and do not take it out-of-flow.
            if (c.isPositionedOutOfFlow())
                continue;
            _items.emplaceBack(input, c, _isRowOriented(_direction), containingBlock);
        }
    }

    // 0. MARK: Empty flex items list ------------------------------------------------------

    Res<None, Output> returnIfNoFlexItems(Box& box, FragmentBuilder& fragBuilder, Vec<Rc<PlaceholderFragment>>& outOfFlowChildren, Input input) {
        if (_items.len())
            return Ok(NONE);

        auto size = Vec2Au{
            input.knownSize.width.unwrapOr(0_au),
            input.knownSize.height.unwrapOr(0_au),
        };

        _appendOutOfFlowChildren(box, outOfFlowChildren, fragBuilder);

        return Output{
            .fragment = fragBuilder.buildBoxFromInput(input, size),
            .size = size,
            .completelyLaidOut = true,
            .breakpoint = Some(Breakpoint::bottomOfMonolithicBox(box)),
        };
    }

    // 2. MARK: Available main and cross space for the flex items --------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-available

    Vec2Au availableSpace = {};

    void _determineCrossSpaceForIntrinsicSizes(Input input) {

        // https://www.w3.org/TR/css-flexbox-1/#intrinsic-cross-sizes
        if (not _isRowOriented(_direction) and _wrap == Keywords::WRAP) {
            auto newInitiallyAvailableCrossSpace = Limits<Au>::MIN;
            for (auto& item : _items) {
                newInitiallyAvailableCrossSpace = max(
                    newInitiallyAvailableCrossSpace,
                    item.getCrossSizeMinMaxContentContribution(
                        input.intrinsic == IntrinsicSize::MIN_CONTENT,
                        availableSpace
                    )
                );
            }
            fa.crossAxis(availableSpace) = newInitiallyAvailableCrossSpace;
        }
    }

    void _determineAvailableMainAndCrossSpace(
        Input input
    ) {
        availableSpace = {
            input.knownSize.width.unwrapOr(input.availableSpace.x),
            input.knownSize.height.unwrapOr(input.availableSpace.y),
        };

        if (isMinMaxIntrinsicSize(input.intrinsic))
            _determineCrossSpaceForIntrinsicSizes(input);
    }

    // 3. MARK: Flex base size and hypothetical main size of each item ---------
    // https://www.w3.org/TR/css-flexbox-1/#algo-main-item

    void _determineFlexBaseSizeAndHypotheticalMainSize(Box& box, Input input) {
        Opt<Au> containerDefiniteMainSize = fa.mainAxis(input.knownSize);
        if (fa.mainAxis(*box.style).is<Style::PxPercent>()) {
            containerDefiniteMainSize = Some(Layout::resolve(fa.mainAxis(*box.style).expect<Style::PxPercent>(), fa.mainAxis(input.containingBlock)));
        }

        for (auto& i : _items) {
            i.computeFlexBaseSize(
                containerDefiniteMainSize,
                input.intrinsic
            );

            i.computeHypotheticalMainSize(availableSpace);

            // Speculate margins before following steps
            i.speculateValues(
                {
                    .fragmentainer = input.fragmentainer,
                    .knownSize = fa.extractMainAxisAndFillOptOther(i.flexBaseSize),
                    .availableSpace = availableSpace,
                }
            );
        }
    }

    // 4. MARK: Determine the main size of the flex container ------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-main-container

    Au _usedMainSize = {};

    // https://github.com/w3c/csswg-drafts/issues/8884
    void _computeIntrinsicSizeWebCompat(bool isMin) {
        _usedMainSize = 0_au;
        for (auto& flexItem : _items) {
            auto contrib = flexItem.getMainSizeMinMaxContentContribution(
                isMin,
                availableSpace
            );

            bool cantMove = flexItem.grow == 0 and flexItem.flexBaseSize > contrib;
            cantMove |= flexItem.shrink == 0 and flexItem.flexBaseSize < contrib;

            if (cantMove and not flexItem.basis.is<Keywords::Content>())
                _usedMainSize += flexItem.flexBaseSize;
            else
                _usedMainSize += contrib;
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#intrinsic-main-sizes
    void _computeIntrinsicSizeMinMultiline() {
        // However, for a multi-line container, it is simply the largest min-content contribution of all the flex items
        // in the flex container.
        Au largestMinContentContrib = Limits<Au>::MIN;
        for (usize i = 0; i < _items.len(); ++i) {
            auto& flexItem = _items[i];

            largestMinContentContrib = max(
                largestMinContentContrib,
                flexItem.getMainSizeMinMaxContentContribution(
                    true,
                    availableSpace
                )
            );
        }

        _usedMainSize = max(_usedMainSize, largestMinContentContrib);
    }

    void columnFlowIntrinsicSize() {
        // NOTE: not CSS-compliant, but web-compatible. Its what chrome does.
        _usedMainSize = 0_au;
        for (auto& flexItem : _items) {
            _usedMainSize += flexItem.hypoMainSize + flexItem.getMargin(FlexItem::BOTH_MAIN);
        }
    }

    void _determineMainSize(Input input, Box& box) {
        _usedMainSize =
            _isRowOriented(_direction)
                ? input.knownSize.x.unwrapOr(0_au)
                : input.knownSize.y.unwrapOr(0_au);

        // NOSPEC: After manually testing with different browsers and checking Chrome's source code, it was found this
        // this non-spec behavior.
        if (not fa.isRowOriented) {
            auto heightWrapSizing = box.style->sizing->height;

            if (input.intrinsic != IntrinsicSize::AUTO or
                heightWrapSizing.is<Keywords::MaxContent>() or
                heightWrapSizing.is<Keywords::MinContent>() or
                heightWrapSizing.is<Keywords::Auto>()) {
                columnFlowIntrinsicSize();
            }

            return;
        }

        // https://drafts.csswg.org/css-flexbox-1/#intrinsic-main-sizes-ideal
        // https://github.com/w3c/csswg-drafts/issues/8884
        // The current state of the draft singles out the
        // Multi-line min-content (https://drafts.csswg.org/css-flexbox-1/#intrinsic-main-sizes-multiline)
        // while expecting other cases to be handled by the "web-compatible" algorithm
        if (_wrap == Keywords::WRAP and input.intrinsic == IntrinsicSize::MIN_CONTENT) {
            _computeIntrinsicSizeMinMultiline();
        } else if (input.intrinsic != IntrinsicSize::AUTO) {
            _computeIntrinsicSizeWebCompat(input.intrinsic == IntrinsicSize::MIN_CONTENT);
        }
    }

    // 5. MARK: Collect flex items into flex lines -----------------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-line-break

    Vec<FlexLine>
        _lines = {};

    // https://www.w3.org/TR/css-flexbox-1/#intrinsic-main-sizes
    void _collectFlexItemsInfoFlexLinesWrap() {

        usize si = 0;
        while (si < _items.len()) {
            usize ei = si;

            Au currLineSize = 0_au;
            while (ei < _items.len()) {

                Au itemContribution = _items[ei].hypoMainSize;

                itemContribution += _items[ei].getMargin(FlexItem::BOTH_MAIN);
                // TODO: ignoring breaks for now
                if (currLineSize + itemContribution <= _usedMainSize + Au{0.01} or currLineSize == 0_au) {
                    currLineSize += itemContribution;
                    ei++;
                } else
                    break;
            }

            _lines.emplaceBack(mutSub(_items, si, ei), fa.isRowOriented);

            si = ei;
        }
    }

    void _collectFlexItemsIntoFlexLines() {
        if (_wrap == Keywords::NOWRAP) {
            _lines.emplaceBack(_items, fa.isRowOriented);
        } else {
            _collectFlexItemsInfoFlexLinesWrap();
        }

        if (_isReverse(_direction))
            for (auto& flexLine : _lines)
                reverse(flexLine.items);
    }

    // 6. MARK: Resolve the flexible lengths -----------------------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-flex

    void _resolveFlexibleLengths() {
        for (auto& flexLine : _lines) {
            Au sumItemsHypotheticalMainSizes{0};
            for (auto const& flexItem : flexLine.items) {
                sumItemsHypotheticalMainSizes +=
                    flexItem.hypoMainSize + flexItem.getMargin(FlexItem::BOTH_MAIN);
            }

            bool matchedSize = sumItemsHypotheticalMainSizes == _usedMainSize;
            bool flexCaseIsGrow = sumItemsHypotheticalMainSizes < _usedMainSize;

            Vec<FlexItem*> unfrozenItems{flexLine.items.len()};
            Vec<FlexItem*> frozenItems{flexLine.items.len()};

            Au sumFrozenOuterSizes{0};
            for (auto& flexItem : flexLine.items) {
                if (
                    matchedSize or
                    (flexCaseIsGrow and flexItem.flexBaseSize > flexItem.hypoMainSize) or
                    (not flexCaseIsGrow and flexItem.flexBaseSize < flexItem.hypoMainSize) or
                    (flexItem.grow == 0 and flexCaseIsGrow) or
                    (flexItem.shrink == 0 and not flexCaseIsGrow)
                ) {
                    fa.mainAxis(flexItem.usedSize) = flexItem.hypoMainSize;
                    frozenItems.pushBack(&flexItem);
                    sumFrozenOuterSizes +=
                        fa.mainAxis(flexItem.usedSize) +
                        flexItem.getMargin(FlexItem::BOTH_MAIN);
                } else {
                    fa.mainAxis(flexItem.usedSize) = flexItem.flexBaseSize;
                    unfrozenItems.pushBack(&flexItem);
                }
            }

            auto computeStats = [&]() {
                Au sumOfUnfrozenOuterSizes{0};
                f64 sumUnfrozenFlexFactors{0};
                for (auto* flexItem : unfrozenItems) {
                    sumOfUnfrozenOuterSizes +=
                        flexItem->flexBaseSize + flexItem->getMargin(FlexItem::BOTH_MAIN);

                    sumUnfrozenFlexFactors +=
                        flexCaseIsGrow
                            ? flexItem->grow
                            : flexItem->shrink;
                }

                return Tuple<Au, f64>(sumOfUnfrozenOuterSizes, sumUnfrozenFlexFactors);
            };

            auto [sumUnfrozenOuterSizes, _] = computeStats();
            // FIXME: weird types of spaces and sizes here, since free space can be negative
            f64 initialFreeSpace = f64{_usedMainSize} - f64{sumUnfrozenOuterSizes + sumFrozenOuterSizes};

            while (unfrozenItems.len()) {
                auto [sumUnfrozenOuterSizes, sumUnfrozenFlexFactors] = computeStats();
                auto freeSpace = f64{_usedMainSize} - f64{sumUnfrozenOuterSizes + sumFrozenOuterSizes};

                if (
                    sumUnfrozenFlexFactors < 1 and
                    Math::abs(initialFreeSpace * sumUnfrozenFlexFactors) < Math::abs(freeSpace)
                )
                    freeSpace = initialFreeSpace * sumUnfrozenFlexFactors;

                if (flexCaseIsGrow) {
                    for (auto* flexItem : unfrozenItems) {
                        f64 ratio = flexItem->grow / sumUnfrozenFlexFactors;

                        fa.mainAxis(flexItem->usedSize) = flexItem->flexBaseSize + Au{ratio * freeSpace};
                    }
                } else {
                    Au sumScaledFlexShrinkFactor{0};
                    for (auto* flexItem : unfrozenItems) {
                        sumScaledFlexShrinkFactor += flexItem->getScaledFlexShrinkFactor();
                    }

                    for (auto* flexItem : unfrozenItems) {
                        // NOTE: sumScaledFlexShrinkFactor = 0 is not covered in spec, but implemented by WeasyPrint
                        // https://github.com/Kozea/WeasyPrint/blob/c74b4780149589ed801282e97a4a947362e20d6d/weasyprint/layout/flex.py#L411C29-L412C78
                        if (sumScaledFlexShrinkFactor == 0_au) {
                            fa.mainAxis(flexItem->usedSize) = flexItem->flexBaseSize;
                        } else {
                            auto ratio = flexItem->getScaledFlexShrinkFactor() / sumScaledFlexShrinkFactor;
                            fa.mainAxis(flexItem->usedSize) =
                                flexItem->flexBaseSize - Au{ratio * Math::abs(freeSpace)};
                        }
                    }
                }

                Au totalViolation{0};

                auto clampAndFloorContentBox = [&](FlexItem* flexItem) {
                    auto [minPrefferedSize, maxPrefferedSize] = flexItem->getMinMaxPrefferedSize(
                        fa.isRowOriented,
                        availableSpace
                    );
                    auto clampedSize = clamp(fa.mainAxis(flexItem->usedSize), minPrefferedSize, maxPrefferedSize);

                    // TODO: should consider padding and border so content size is not negative
                    auto minSizeFlooringContentSizeAt0 = 0_au;

                    return max(clampedSize, minSizeFlooringContentSizeAt0);
                };

                // TODO: assuming row orientation here

                for (auto* flexItem : unfrozenItems) {
                    Au clampedSize = clampAndFloorContentBox(flexItem);
                    totalViolation += clampedSize - fa.mainAxis(flexItem->usedSize);
                }
                for (auto* flexItem : frozenItems) {
                    Au clampedSize = clampAndFloorContentBox(flexItem);
                    totalViolation += clampedSize - fa.mainAxis(flexItem->usedSize);
                }

                if (totalViolation == 0_au) {
                    for (usize i = 0; i < unfrozenItems.len(); ++i) {
                        auto* flexItem = unfrozenItems[i];
                        Au clampedSize = clampAndFloorContentBox(flexItem);
                        fa.mainAxis(flexItem->usedSize) = clampedSize;
                    }

                    for (auto* flexItem : unfrozenItems)
                        frozenItems.pushBack(flexItem);
                    unfrozenItems.clear();
                } else {
                    Vec<usize> indexesToFreeze;
                    if (totalViolation < 0_au) {
                        for (usize i = 0; i < unfrozenItems.len(); ++i) {
                            auto* flexItem = unfrozenItems[i];
                            Au clampedSize = clampAndFloorContentBox(flexItem);

                            if (clampedSize < fa.mainAxis(flexItem->usedSize))
                                indexesToFreeze.pushBack(i);
                        }
                    } else {
                        for (usize i = 0; i < unfrozenItems.len(); ++i) {
                            auto* flexItem = unfrozenItems[i];
                            Au clampedSize = clampAndFloorContentBox(flexItem);

                            if (clampedSize > fa.mainAxis(flexItem->usedSize))
                                indexesToFreeze.pushBack(i);
                        }
                    }
                    for (usize i = 0; i < unfrozenItems.len(); ++i) {
                        auto* flexItem = unfrozenItems[i];
                        Au clampedSize = clampAndFloorContentBox(flexItem);
                        fa.mainAxis(flexItem->usedSize) = clampedSize;
                    }

                    for (int j = indexesToFreeze.len() - 1; j >= 0; j--) {
                        usize i = indexesToFreeze[j];

                        sumFrozenOuterSizes +=
                            fa.mainAxis(unfrozenItems[i]->usedSize) +
                            unfrozenItems[i]->getMargin(FlexItem::BOTH_MAIN);
                        frozenItems.pushBack(unfrozenItems[i]);

                        // fast delete of unordered buf
                        std::swap(unfrozenItems[i], unfrozenItems[unfrozenItems.len() - 1]);
                        unfrozenItems.popBack();
                    }
                }
            }
        }
    }

    // 7. MARK: Determine the hypothetical cross size of each item -------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-cross-item

    void _determineHypotheticalCrossSize(Input input) {
        for (auto& i : _items) {
            Au availableCrossSpace = fa.crossAxis(availableSpace) - i.getMargin(FlexItem::BOTH_CROSS);

            if (fa.mainAxis(*i.box->style).is<Keywords::Auto>() and
                fa.crossAxis(*i.box->style).is<Keywords::Auto>())
                input.intrinsic = IntrinsicSize::STRETCH_TO_FIT;

            i.speculateValues(
                {
                    .fragmentainer = input.fragmentainer,
                    .knownSize = fa.extractMainAxisAndFillOptOther(i.usedSize),
                    .availableSpace = fa.extractMainAxisAndFillOther(i.usedSize, availableCrossSpace),
                    .containingBlock = fa.extractMainAxisAndFillOther(i.usedSize, availableCrossSpace),
                }
            );
        }
    }

    // 8. MARK: Calculate the cross size of each flex line ---------------------

    // https://www.w3.org/TR/css-flexbox-1/#intrinsic-cross-sizes
    void _calculateCrossSizeOfEachFlexLineIntrinsicSize(Input input) {

        for (auto& flexLine : _lines) {
            if (input.intrinsic == IntrinsicSize::MIN_CONTENT)
                for (auto& flexItem : flexLine.items) {
                    flexLine.crossSize = max(
                        flexLine.crossSize,
                        flexItem.getCrossSizeMinMaxContentContribution(
                            true,
                            availableSpace
                        )
                    );
                }
            else
                for (auto& flexItem : flexLine.items) {
                    flexLine.crossSize = max(
                        flexLine.crossSize,
                        flexItem.getCrossSizeMinMaxContentContribution(
                            false,
                            availableSpace
                        )
                    );
                }
        }
    }

    // https://www.w3.org/TR/css-flexbox-1/#algo-cross-line
    void _calculateCrossSizeOfEachFlexLineNonIntrinsicSize(Input input) {
        if (_lines.len() == 1 and fa.crossAxis(input.knownSize)) {
            first(_lines).crossSize = fa.crossAxis(input.knownSize).expect();
            return;
        }

        // FIXME: this is a workaround since I still dont get the concepts required to implement it; also the workaround
        // is not considering the vertical margin, which I don't know if it should or not
        for (auto& flexLine : _lines) {
            Au maxOuterHypCrossSize{0};
            Au maxDistBaselineCrossStartEdge{0};
            Au maxDistBaselineCrossEndEdge{0};

            for (auto& flexItem : flexLine.items) {
                if (
                    flexItem.box->style->aligns.alignSelf == Style::Align::FIRST_BASELINE and
                    not flexItem.hasAnyCrossMarginAuto() /* and
                    inline-axis is parallel to main-axis*/
                ) {
                    /* Find the largest of the distances between each item’s baseline and its hypothetical outer
                    cross-start edge, and the largest of the distances between each item’s baseline and its hypothetical
                    outer cross-end edge, and sum these two values.
                    TODO
                    */
                    maxDistBaselineCrossStartEdge = max(maxDistBaselineCrossStartEdge, 0_au);
                    maxDistBaselineCrossEndEdge = max(maxDistBaselineCrossEndEdge, 0_au);
                } else {
                    maxOuterHypCrossSize = max(
                        maxOuterHypCrossSize,
                        fa.crossAxis(flexItem.speculativeSize) +
                            flexItem.getMargin(FlexItem::BOTH_CROSS)
                    );
                }
            }
            flexLine.crossSize = max(
                maxOuterHypCrossSize,
                maxDistBaselineCrossStartEdge + maxDistBaselineCrossEndEdge
            );
        }
    }

    void _calculateCrossSizeOfEachFlexLine(Input input) {
        if (isMinMaxIntrinsicSize(input.intrinsic)) {
            _calculateCrossSizeOfEachFlexLineIntrinsicSize(input);
            // TODO: follow specs
        } else {
            _calculateCrossSizeOfEachFlexLineNonIntrinsicSize(input);
        }
    }

    // 9. MARK: Handle 'align-content: stretch' --------------------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-line-stretch

    void _handleAlignContentStretch(Input input, Box& box) {
        // FIXME: If the flex container has a definite cross size <=?=> f.style->sizing->height.type != Size::Type::AUTO
        if (
            not(input.intrinsic == IntrinsicSize::MIN_CONTENT) and
            (fa.crossAxis(*box.style).is<Keywords::Auto>() or fa.crossAxis(input.knownSize)) and
            // https://drafts.csswg.org/css-align-3/#distribution-flex
            // normal behaves as stretch.
            (box.style->aligns.alignContent == Style::Align::STRETCH or box.style->aligns.alignContent == Style::Align::NORMAL)
        ) {
            Au sumOfCrossSizes{0};
            for (auto& flexLine : _lines)
                sumOfCrossSizes += flexLine.crossSize;
            if (fa.crossAxis(availableSpace) > sumOfCrossSizes) {
                Au toDistribute = (fa.crossAxis(availableSpace) - sumOfCrossSizes) / _lines.len();
                for (auto& flexLine : _lines) {
                    flexLine.crossSize += toDistribute;
                }
            }
        }
    }

    // 10. MARK: Collapse visibility:collapse items ----------------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-visibility

    void _collapseVisibilityCollapseItems() {
        // TODO: simplify first try (assume not the case)
    }

    // 11. MARK: Determine the used cross size of each flex item ---------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-stretch

    void _determineUsedCrossSize(Box& box, Input input) {
        for (auto& flexLine : _lines) {
            for (auto& flexItem : flexLine.items) {
                Style::Align itemAlign = flexItem.box->style->aligns.alignSelf;
                if (itemAlign == Style::Align::AUTO)
                    itemAlign = box.style->aligns.alignItems;

                if (
                    // https://drafts.csswg.org/css-align-3/#align-flex
                    // normal Behavior: Behaves as stretch.
                    (itemAlign == Style::Align::STRETCH or itemAlign == Style::Align::NORMAL) and
                    fa.crossAxis(*flexItem.box->style).is<Keywords::Auto>() and
                    not flexItem.hasAnyCrossMarginAuto()
                ) {
                    fa.crossAxis(flexItem.usedSize) =
                        flexLine.crossSize - flexItem.getMargin(FlexItem::BOTH_CROSS);

                    auto [minPrefferedSize, maxPrefferedSize] = flexItem.getMinMaxPrefferedSize(
                        not fa.isRowOriented,
                        availableSpace
                    );
                    fa.crossAxis(flexItem.usedSize) = clamp(
                        fa.crossAxis(flexItem.usedSize),
                        minPrefferedSize,
                        maxPrefferedSize
                    );
                } else if (input.intrinsic == IntrinsicSize::MIN_CONTENT) {
                    fa.crossAxis(flexItem.usedSize) = flexItem.getCrossSizeMinMaxContentContribution(
                        true,
                        availableSpace
                    ) - flexItem.getMargin(FlexItem::BOTH_CROSS);
                } else if (input.intrinsic == IntrinsicSize::MAX_CONTENT) {
                    fa.crossAxis(flexItem.usedSize) = flexItem.getCrossSizeMinMaxContentContribution(
                        false,
                        availableSpace
                    ) - flexItem.getMargin(FlexItem::BOTH_CROSS);
                } else {
                    fa.crossAxis(flexItem.usedSize) = fa.crossAxis(flexItem.speculativeSize);
                }
            }
        }
    }

    // 12. MARK: Distribute any remaining free space ---------------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-main-align

    void _distributeRemainingFreeSpace(Box& box, Input input) {
        for (auto& flexLine : _lines) {
            Au occupiedMainSize{0};
            for (auto& flexItem : flexLine.items) {
                occupiedMainSize +=
                    fa.mainAxis(flexItem.usedSize) + flexItem.getMargin(FlexItem::BOTH_MAIN);
            }

            bool usedAutoMargins = false;
            if (_usedMainSize > occupiedMainSize) {
                usize countOfAutos = 0;

                for (auto& flexItem : flexLine.items) {
                    countOfAutos += bool(fa.startMainAxis(*flexItem.box->style->margin).is<Keywords::Auto>());
                    countOfAutos += bool(fa.endMainAxis(*flexItem.box->style->margin).is<Keywords::Auto>());
                }

                if (countOfAutos) {
                    Au marginsSize = (_usedMainSize - occupiedMainSize) / countOfAutos;
                    for (auto& flexItem : flexLine.items) {
                        if (fa.startMainAxis(*flexItem.box->style->margin).is<Keywords::Auto>())
                            fa.startMainAxis(flexItem.margin) = Some(marginsSize);
                        if (fa.endMainAxis(*flexItem.box->style->margin).is<Keywords::Auto>())
                            fa.endMainAxis(flexItem.margin) = Some(marginsSize);
                    }

                    usedAutoMargins = true;
                    occupiedMainSize = _usedMainSize;
                }
            }

            if (not usedAutoMargins) {
                for (auto& flexItem : flexLine.items) {
                    if (fa.startMainAxis(*flexItem.box->style->margin).is<Keywords::Auto>())
                        fa.startMainAxis(flexItem.margin) = Some(0_au);
                    if (fa.endMainAxis(*flexItem.box->style->margin).is<Keywords::Auto>())
                        fa.endMainAxis(flexItem.margin) = Some(0_au);
                }
            }

            if (input.generateFragment) {
                // This is done after any flexible lengths and any auto margins have been resolved.
                // NOTE: justifying doesnt change sizes/margins, thus will only run when committing and setting positions
                auto justifyContent = box.style->aligns.justifyContent.keyword;
                if (_isReverse(_direction)) {
                    if (justifyContent == Style::Align::FLEX_START)
                        justifyContent = Style::Align::FLEX_END;
                    else if (justifyContent == Style::Align::FLEX_END)
                        justifyContent = Style::Align::FLEX_START;
                }
                flexLine.justifyContent(
                    justifyContent,
                    _usedMainSize,
                    occupiedMainSize
                );
            }
        }
    }

    // 13. MARK: Resolve cross-axis auto margins -------------------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-cross-margins

    void _resolveCrossAxisAutoMargins() {
        for (auto& l : _lines) {
            for (auto& i : l.items) {

                auto marginStyle = *i.box->style->margin;

                bool startCrossMarginIsAuto = fa.startCrossAxis(marginStyle).is<Keywords::Auto>().has();
                bool endCrossMarginIsAuto = fa.endCrossAxis(marginStyle).is<Keywords::Auto>().has();

                if (startCrossMarginIsAuto or endCrossMarginIsAuto) {
                    if (fa.crossAxis(i.usedSize) + i.getMargin(FlexItem::BOTH_CROSS) < l.crossSize) {
                        if (not startCrossMarginIsAuto and endCrossMarginIsAuto) {
                            auto startMargin = i.getMargin(FlexItem::START_CROSS);
                            Au freeCrossSpace = l.crossSize - fa.crossAxis(i.usedSize) - startMargin;
                            fa.endCrossAxis(i.margin) = Some(freeCrossSpace);

                        } else if (startCrossMarginIsAuto and not endCrossMarginIsAuto) {
                            auto endMargin = i.getMargin(FlexItem::END_CROSS);
                            Au freeCrossSpace = l.crossSize - fa.crossAxis(i.usedSize) - endMargin;
                            fa.startCrossAxis(i.margin) = Some(freeCrossSpace);
                        } else {
                            Au freeCrossSpace = l.crossSize - fa.crossAxis(i.usedSize);
                            fa.endCrossAxis(i.margin) =
                                fa.startCrossAxis(i.margin) = Some(freeCrossSpace / 2_au);
                        }
                        fa.crossAxis(i.position) = i.getMargin(FlexItem::START_CROSS);
                    } else {
                        if (i.box->style->margin->top.is<Keywords::Auto>())
                            fa.startCrossAxis(i.margin) = Some(0_au);

                        // FIXME: not sure if the following is what the specs want
                        if (l.crossSize > fa.crossAxis(i.usedSize))
                            fa.endCrossAxis(i.margin) = Some(l.crossSize - fa.crossAxis(i.usedSize));
                    }
                }
            }
        }
    }

    // 14. MARK: Align all flex items ------------------------------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-cross-align

    void _alignAllFlexItems(Box& box) {
        for (auto& flexLine : _lines) {
            for (auto& flexItem : flexLine.items) {
                flexItem.alignItem(
                    flexLine.crossSize,
                    box.style->aligns.alignItems.keyword
                );
            }
        }
    }

    // 15. MARK: Determine the flex container’s used cross size ----------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-cross-container
    // https://www.w3.org/TR/css-flexbox-1/#intrinsic-cross-sizes

    Au _usedCrossSizeByLines{0};
    Au _usedCrossSize{0};

    void _determineFlexContainerUsedCrossSize(Input input, Box& box) {
        for (auto& flexLine : _lines) {
            _usedCrossSizeByLines += flexLine.crossSize;
        }

        if (isMinMaxIntrinsicSize(input.intrinsic) or
            fa.crossAxis(*box.style).is<Keywords::Auto>())
            _usedCrossSize = _usedCrossSizeByLines;
        else if (fa.crossAxis(input.knownSize))
            _usedCrossSize = fa.crossAxis(input.knownSize).expect();
        else
            _usedCrossSize = _usedCrossSizeByLines;

        // TODO: clamp usedCrossSize
    }

    // 16. MARK: Align all flex lines ------------------------------------------
    // https://www.w3.org/TR/css-flexbox-1/#algo-line-align

    void _alignAllFlexLines(Box& box) {
        Au availableCrossSpace = fa.crossAxis(availableSpace) - _usedCrossSizeByLines;

        auto alignContentFlexStart = [&]() {
            Au currPositionCross{0};
            for (auto& flexLine : _lines) {
                fa.crossAxis(flexLine.position) = currPositionCross;
                currPositionCross += flexLine.crossSize;
            }
        };

        auto alignContentCenter = [&]() {
            Au currPositionCross{availableCrossSpace / 2_au};
            for (auto& flexLine : _lines) {
                fa.crossAxis(flexLine.position) = currPositionCross;
                currPositionCross += flexLine.crossSize;
            }
        };

        switch (box.style->aligns.alignContent.keyword) {
        case Style::Align::FLEX_END: {
            Au currPositionCross{availableCrossSpace};
            for (auto& flexLine : _lines) {
                fa.crossAxis(flexLine.position) = currPositionCross;
                currPositionCross += flexLine.crossSize;
            }
            break;
        }

        case Style::Align::CENTER: {
            alignContentCenter();
            break;
        }

        case Style::Align::SPACE_AROUND: {
            if (availableCrossSpace < 0_au) {
                alignContentCenter();
            } else {
                Au gapSize = availableCrossSpace / (_lines.len());

                Au currPositionCross{gapSize / 2_au};
                for (auto& flexLine : _lines) {
                    fa.crossAxis(flexLine.position) = currPositionCross;
                    currPositionCross += flexLine.crossSize + gapSize;
                }
            }
            break;
        }

        case Style::Align::SPACE_BETWEEN: {
            if (availableCrossSpace < 0_au or _lines.len() == 1)
                alignContentFlexStart();
            else {
                Au gapSize = availableCrossSpace / (_lines.len() - 1);

                Au currPositionCross{0};
                for (auto& flexLine : _lines) {
                    fa.crossAxis(flexLine.position) = currPositionCross;
                    currPositionCross += flexLine.crossSize + gapSize;
                }
            }
            break;
        }

        case Style::Align::FLEX_START:
        default:
            alignContentFlexStart();
        }
    }

    // XX. MARK: Commit --------------------------------------------------------

    void _commitItem(FragmentBuilder& fragBuilder, Vec<Rc<PlaceholderFragment>>& outOfFlowChildren, Input const& input, FlexItem& flexItem, Vec2Au position) {
        UsedSpacings usedSpacings{
            .padding = flexItem.padding,
            .borders = flexItem.borders,
            .margin = flexItem.resolvedMargin(),
        };

        Input childInput{
            .fragmentainer = input.fragmentainer,
            .generateFragment = true,
            .usedSpacings = usedSpacings,
            .knownSize = {
                Some(flexItem.usedSize.x),
                Some(flexItem.usedSize.y),
            },
            .position = position,
            .availableSpace = availableSpace,
            .containingBlock = fa.buildPair(_usedMainSize, _usedCrossSize),
            .runningPosition = input.runningPosition,
            .pageNumber = input.pageNumber,
        };

        if (flexItem.box->style->position == Keywords::RELATIVE) {
            childInput.position += relativePositionOffset(*flexItem.box, input.containingBlock);
        }

        input.fragmentainer->enterMonolithicBox();
        auto output = layoutBorderBox(*flexItem.box, childInput);
        input.fragmentainer->leaveMonolithicBox();

        outOfFlowChildren.pushBack(output.outOfFlowStash);
        fragBuilder.addChildIfAny(output.fragment);
    }

    // Commit a step which is entirely in the current fragmentainer.
    void _commitStep(FragmentBuilder& fragBuilder, Vec<Rc<PlaceholderFragment>>& outOfFlowChildren, Input const& input, usize i, Au stepPosition) {
        for (auto& flexItem : _stepItems(i)) {
            Vec2Au position = {input.position.x + flexItem.position.x, stepPosition};
            if (fa.isRowOriented) {
                position.x += _lines[i].position.x;
                position.y += flexItem.position.y;
            } else {
                position.x += first(_lines).position.x;
                position.y += flexItem.getMargin(FlexItem::START_MAIN);
            }
            _commitItem(fragBuilder, outOfFlowChildren, input, flexItem, position);
        }
    }

    Opt<Rc<Fragment>> _commit(FragmentBuilder& fragBuilder, Vec<Rc<PlaceholderFragment>>& outOfFlowChildren, Input input) {
        if (not input.generateFragment)
            return NONE;

        // NOTE: Flex items positions are relative to their flex lines;
        //       however, since flex lines are virtual elements,
        //       items positions need to be adapted before committing
        //       to refer to the flex container. This however wont change
        //       the sizes, and will be done only when committing
        for (auto& flexLine : _lines) {
            for (auto& flexItem : flexLine.items) {
                _commitItem(fragBuilder, outOfFlowChildren, input, flexItem, flexItem.position + flexLine.position + input.position);
            }
        }

        return Some(fragBuilder.buildBox(input.position, fa.buildPair(_usedMainSize, _usedCrossSize), input.usedSpacings));
    }

    void _appendOutOfFlowChildren(Box& box, Vec<Rc<PlaceholderFragment>>& outOfFlowChildren, FragmentBuilder& fragBuilder) {
        for (auto& c : box.children()) {
            if (oneOf(c.style->position, Keywords::ABSOLUTE, Keywords::FIXED)) {
                // FIXME: Follow spec.
                // https://www.w3.org/TR/css-flexbox-1/#abspos-items
                RectAu staticPosRect = {};

                auto placeholder = makeRc<PlaceholderFragment>(c, staticPosRect);

                fragBuilder.addChildIfAny(Some(placeholder));
                outOfFlowChildren.pushBack(placeholder);
            }
        }
    }

    // XX. MARK: Fragmentation -------------------------------------------------
    // https://www.w3.org/TR/css-flexbox-1/#pagination

    // NOTE: A flex container is fragmented as a sequence of steps laid out one below the other: the flex lines of a
    //       row container, or the flex items of a single-line column container. The items of a step are fragmented as
    //       parallel flows, like the cells of a table row.
    //       https://www.w3.org/TR/css-break-3/#parallel-flows

    bool _isFragmentable(Input const& input) const {
        if (input.knownSize.height)
            return false;
        // NOTE: The items of a reversed container are already in their visual order.
        return fa.isRowOriented or _lines.len() == 1;
    }

    usize _stepsLen() const {
        return fa.isRowOriented ? _lines.len() : first(_lines).items.len();
    }

    MutSlice<FlexItem> _stepItems(usize i) {
        return fa.isRowOriented ? _lines[i].items : mutSub(first(_lines).items, i, i + 1);
    }

    Au _stepSize(usize i) {
        if (fa.isRowOriented)
            return _lines[i].crossSize;
        auto& flexItem = first(_lines).items[i];
        return flexItem.usedSize.y + flexItem.getMargin(FlexItem::BOTH_MAIN);
    }

    bool _isBreakAvoidedAfterStep(Box& box, usize i) {
        auto isAvoid = [](auto const& value) {
            return oneOf(value, Keywords::AVOID, Keywords::AVOID_PAGE);
        };

        if (isAvoid(box.style->break_->inside))
            return true;

        for (auto& flexItem : _stepItems(i))
            if (isAvoid(flexItem.box->style->break_->after))
                return true;

        for (auto& flexItem : _stepItems(i + 1))
            if (isAvoid(flexItem.box->style->break_->before))
                return true;

        return false;
    }

    struct StepOutput {
        Au size = 0_au;
        bool completelyLaidOut = true;
        Vec<Opt<Breakpoint>> breakpoints = {};
    };

    // Lay out the part of a step which goes in the current fragmentainer.
    // NOSPEC: The items are aligned to the start of the cross axis, except for the stretched ones.
    StepOutput _layoutFragmentedStep(Box& box, FragmentBuilder& fragBuilder, Vec<Rc<PlaceholderFragment>>& outOfFlowChildren, Input const& input, usize i, Au stepPosition, MutCursor<Breakpoint> prev, MutCursor<Breakpoint> curr, bool atFragmentainerStart) {
        StepOutput step;
        Vec<Rc<Fragment>> stretchedFragments;
        Vec2Au linePosition = fa.isRowOriented ? _lines[i].position : first(_lines).position;

        auto breakpointOf = [](MutCursor<Breakpoint> parent, usize j) -> MutCursor<Breakpoint> {
            if (not parent or j >= parent->children.len() or not parent->children[j])
                return nullptr;
            return &parent->children[j].expect();
        };

        auto isBeforeItem = [](Breakpoint const& breakpoint) {
            return breakpoint.endIdx == 0;
        };

        auto items = _stepItems(i);
        for (usize j = 0; j < items.len(); ++j) {
            auto& flexItem = items[j];
            auto& style = *flexItem.box->style;

            // NOTE: Nothing is left of the items which ended in a previous fragmentainer. They don't take part in the
            //       appeal of the next breakpoint either.
            auto endOfItem = Breakpoint::bottomOfMonolithicBox(*flexItem.box).withAppeal(Breakpoint::Appeal::MAX);

            auto itemPrev = breakpointOf(prev, j);
            if (itemPrev and itemPrev->completelyLaidOut) {
                step.breakpoints.pushBack(Some(endOfItem));
                continue;
            }
            if (itemPrev and isBeforeItem(*itemPrev))
                itemPrev = nullptr;

            auto itemCurr = breakpointOf(curr, j);
            if (itemCurr and itemCurr->completelyLaidOut)
                itemCurr = nullptr;
            if (itemCurr and isBeforeItem(*itemCurr))
                continue;

            UsedSpacings usedSpacings{
                .padding = flexItem.padding,
                .borders = flexItem.borders,
                .margin = flexItem.resolvedMargin(),
            };

            // https://www.w3.org/TR/css-break-3/#break-margins
            if (itemPrev or style.margin->top.is<Keywords::Auto>())
                usedSpacings.margin.top = 0_au;
            if (style.margin->bottom.is<Keywords::Auto>())
                usedSpacings.margin.bottom = 0_au;

            bool hasAutoHeight = style.sizing->height.is<Keywords::Auto>().has();
            Opt<Au> knownHeight = NONE;
            if (not itemPrev and not hasAutoHeight)
                knownHeight = Some(flexItem.usedSize.y);

            Input childInput{
                .fragmentainer = input.fragmentainer,
                .generateFragment = input.generateFragment,
                .usedSpacings = usedSpacings,
                .knownSize = {Some(flexItem.usedSize.x), knownHeight},
                .position = {
                    input.position.x + linePosition.x + flexItem.position.x,
                    stepPosition + usedSpacings.margin.top,
                },
                .availableSpace = availableSpace,
                .containingBlock = fa.buildPair(_usedMainSize, _usedCrossSize),
                .runningPosition = input.runningPosition,
                .pageNumber = input.pageNumber,
                .breakpointTraverser = {itemPrev, itemCurr},
                .pendingVerticalSizes = input.pendingVerticalSizes,
                .atFragmentainerStart = atFragmentainerStart,
            };

            if (style.position == Keywords::RELATIVE)
                childInput.position += relativePositionOffset(*flexItem.box, input.containingBlock);

            auto output = layoutBorderBox(*flexItem.box, childInput);
            step.size = max(step.size, output.size.y + usedSpacings.margin.vertical());

            if (output.completelyLaidOut) {
                step.breakpoints.pushBack(Some(endOfItem));
            } else {
                step.completelyLaidOut = false;
                auto breakpoint = output.breakpoint.unwrapOr(Breakpoint::overflow());
                step.breakpoints.pushBack(Some(breakpoint));
            }

            outOfFlowChildren.pushBack(output.outOfFlowStash);
            if (output.fragment) {
                auto align = style.aligns.alignSelf.keyword;
                if (align == Style::Align::AUTO)
                    align = box.style->aligns.alignItems.keyword;

                if (fa.isRowOriented and hasAutoHeight and not flexItem.hasAnyCrossMarginAuto() and
                    oneOf(align, Style::Align::STRETCH, Style::Align::NORMAL))
                    stretchedFragments.pushBack(output.fragment.expect());

                fragBuilder.addChildIfAny(output.fragment);
            }
        }

        for (auto& fragment : stretchedFragments) {
            if (auto boxFragment = fragment.is<BoxFragment>()) {
                auto& metrics = boxFragment->metrics;
                metrics.borderSize.y = max(metrics.borderSize.y, step.size - metrics.margin.vertical());
            }
        }

        return step;
    }

    Output _fragment(Box& box, FragmentBuilder& fragBuilder, Vec<Rc<PlaceholderFragment>>& outOfFlowChildren, Input const& input, usize startAt, Opt<usize> stopAt) {
        // NOTE: Only the sizing of the flex container is monolithic.
        input.fragmentainer->leaveMonolithicBox();
        Defer _ = [&] {
            input.fragmentainer->enterMonolithicBox();
        };

        auto prevIteration = input.breakpointTraverser.prevIteration;
        auto currIteration = input.breakpointTraverser.currIteration;
        bool isDiscoveryMode = input.fragmentainer->isDiscoveryMode();
        bool avoidBreakInside = oneOf(box.style->break_->inside, Keywords::AVOID, Keywords::AVOID_PAGE);

        auto isInsideStep = [](MutCursor<Breakpoint> breakpoint, usize i) {
            return breakpoint and breakpoint->advance == Breakpoint::Advance::DONT and breakpoint->endIdx == i + 1;
        };

        usize stepsLen = _stepsLen();
        usize endAt = min(stopAt.unwrapOr(stepsLen), stepsLen);

        Au blockSize = 0_au;
        bool completelyLaidOut = endAt == stepsLen;
        bool atFragmentainerStart = input.atFragmentainerStart;
        Breakpoint currentBreakpoint;

        for (usize i = startAt; i < endAt; ++i) {
            Au stepPosition = input.position.y + blockSize;
            Au stepSize = _stepSize(i);

            bool startedInPrevFragmentainer = isInsideStep(prevIteration, i);
            bool overflows = not input.fragmentainer->acceptsFit(stepPosition, stepSize, input.pendingVerticalSizes, false);
            bool endsInNextFragmentainer = not isDiscoveryMode and isInsideStep(currIteration, i);

            // NOTE: A step may overflow without offering any breakpoint, its items must still be aligned to the start for
            //       them not to be placed after the end of the fragmentainer.
            // NOTE: The content of the items may overflow them, only laying them out tells if everything fits.
            if (startedInPrevFragmentainer or endsInNextFragmentainer or overflows or isDiscoveryMode) {
                auto step = _layoutFragmentedStep(
                    box, fragBuilder, outOfFlowChildren, input, i, stepPosition,
                    startedInPrevFragmentainer ? prevIteration : nullptr,
                    endsInNextFragmentainer and not isDiscoveryMode ? currIteration : nullptr,
                    atFragmentainerStart
                );

                if (isDiscoveryMode ? not step.completelyLaidOut : endsInNextFragmentainer) {
                    blockSize += step.size;
                    completelyLaidOut = false;
                    if (isDiscoveryMode) {
                        if (auto breakpoint = Breakpoint::fromChildren(std::move(step.breakpoints), i + 1, avoidBreakInside, false))
                            currentBreakpoint.overrideIfBetter(breakpoint.take());
                    }
                    break;
                }

                if (startedInPrevFragmentainer)
                    stepSize = step.size;
            } else if (input.generateFragment) {
                _commitStep(fragBuilder, outOfFlowChildren, input, i, stepPosition);
            }

            blockSize += stepSize;
            if (stepSize > 0_au)
                atFragmentainerStart = false;

            if (i + 1 < stepsLen)
                currentBreakpoint.overrideIfBetter(Breakpoint::classB(i + 1, _isBreakAvoidedAfterStep(box, i)));
        }

        Vec2Au size = {fa.isRowOriented ? _usedMainSize : _usedCrossSize, blockSize};
        auto fragment = fragBuilder.buildBoxFromInput(input, size);
        if (not prevIteration)
            _appendOutOfFlowChildren(box, outOfFlowChildren, fragBuilder);

        return {
            .fragment = fragment,
            .size = size,
            .completelyLaidOut = completelyLaidOut,
            .breakpoint = Some(completelyLaidOut ? Breakpoint::bottomOfMonolithicBox(box) : currentBreakpoint),
            .outOfFlowStash = std::move(outOfFlowChildren),
        };
    }

    // MARK: Public API --------------------------------------------------------

    // FIXME: auto, min and max content values for flex container dimensions are not working as in Chrome; add tests
    Output run(Box& box, Input input, usize startAt, Opt<usize> stopAt) override {
        auto fragBuilder = FragmentBuilder{box};
        Vec<Rc<PlaceholderFragment>> outOfFlowChildren = {};

        // NOTE: Must be checked before entering the monolithic box, breaks are never allowed inside of it.
        bool allowBreak = input.fragmentainer->allowBreak() and input.intrinsic == IntrinsicSize::AUTO;
        bool isDiscoveryMode = allowBreak and input.fragmentainer->isDiscoveryMode();
        auto prevIteration = allowBreak ? input.breakpointTraverser.prevIteration : nullptr;
        auto currIteration = allowBreak ? input.breakpointTraverser.currIteration : nullptr;

        input.fragmentainer->enterMonolithicBox();
        Defer _ = [&] {
            input.fragmentainer->leaveMonolithicBox();
        };

        // NOTE: The sizing doesn't depend on fragmentation, it is shared by all the fragments of the flex container.
        SizingCacheKey sizingKey{input};
        if (_lastSizing == sizingKey) {
            for (auto& c : box.children())
                lookForRunningPosition(input, c);
        } else {
            // HACK: Quick reset for formating context reuse.
            //       Proper reset logic to be implemented in a future commit.
            *this = {box.style->flex->direction, box.style->flex->wrap};

            // 1. Generate anonymous flex items
            // NOTE: Done during box building phase

            // XX. Populate flex items list
            _generateFlexItems(input, box, input.containingBlock);

            try$(returnIfNoFlexItems(box, fragBuilder, outOfFlowChildren, input));

            // 2. Determine the available main and cross space for the flex items.
            _determineAvailableMainAndCrossSpace(input);

            // 3. Determine the flex base size and hypothetical main size of each item
            _determineFlexBaseSizeAndHypotheticalMainSize(box, input);

            // 4. Determine the main size of the flex container
            _determineMainSize(input, box);

            // 5. Collect flex items into flex lines
            _collectFlexItemsIntoFlexLines();

            // 6. Resolve the flexible lengths
            _resolveFlexibleLengths();

            // 7. Determine the hypothetical cross size of each item
            _determineHypotheticalCrossSize(input);

            // 8. Calculate the cross size of each flex line
            _calculateCrossSizeOfEachFlexLine(input);

            // 9. Handle 'align-content: stretch'.
            _handleAlignContentStretch(input, box);

            // 10. Collapse visibility:collapse items.
            _collapseVisibilityCollapseItems();

            // 11. Determine the used cross size of each flex item.
            _determineUsedCrossSize(box, input);

            // 12. Distribute any remaining free space
            _distributeRemainingFreeSpace(box, input);

            // 13. Resolve cross-axis auto margins.
            _resolveCrossAxisAutoMargins();

            // 14. Align all flex items along the cross-axis.
            _alignAllFlexItems(box);

            // 15. Determine the flex container's used cross size
            _determineFlexContainerUsedCrossSize(input, box);

            // 16. Align all flex lines
            _alignAllFlexLines(box);

            _lastSizing = Some(sizingKey);
        }

        Vec2Au usedSize = fa.buildPair(_usedMainSize, _usedCrossSize);

        // XX. Fragment
        bool isFragmented =
            prevIteration or
            (currIteration and not currIteration->completelyLaidOut) or
            isDiscoveryMode or
            not input.fragmentainer->acceptsFit(input.position.y, usedSize.y, input.pendingVerticalSizes, false);

        if (allowBreak and isFragmented) {
            // Nothing is left of a flex container which ended in a previous fragmentainer.
            if (prevIteration and prevIteration->completelyLaidOut)
                return {
                    .fragment = NONE,
                    .size = {usedSize.x, 0_au},
                    .completelyLaidOut = true,
                    .breakpoint = Some(Breakpoint::bottomOfMonolithicBox(box)),
                };

            if (_isFragmentable(input))
                return _fragment(box, fragBuilder, outOfFlowChildren, input, startAt, stopAt);

            if (isDiscoveryMode and
                not input.fragmentainer->acceptsFit(
                    input.position.y,
                    usedSize.y,
                    input.pendingVerticalSizes,
                    input.atFragmentainerStart
                )) {
                return {
                    .fragment = NONE,
                    .size = {},
                    .completelyLaidOut = false,
                    .breakpoint = Some(Breakpoint::overflow()),
                };
            }
        }

        // XX. Commit
        auto fragment = _commit(fragBuilder, outOfFlowChildren, input);
        _appendOutOfFlowChildren(box, outOfFlowChildren, fragBuilder);

        return {
            .fragment = fragment,
            .size = usedSize,
            .completelyLaidOut = true,
            .breakpoint = Some(Breakpoint::bottomOfMonolithicBox(box)),
            .outOfFlowStash = std::move(outOfFlowChildren),
        };
    }
};

export Rc<FormatingContext> constructFlexFormatingContext(Box& box) {
    return makeRc<FlexFormatingContext>(box.style->flex->direction, box.style->flex->wrap);
}

} // namespace Vaev::Layout

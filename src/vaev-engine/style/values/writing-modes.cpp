export module Vaev.Engine:style.values.writingModes;

import Karm.Core;
import Karm.Math;

import :css.values.keywords;
import :css.values.writingModes;

using namespace Karm;

namespace Vaev::Style {

// https://drafts.csswg.org/css-writing-modes-4/#propdef-writing-mode
export using WritingMode = Css::WritingMode;

// https://drafts.csswg.org/css-writing-modes-4/#propdef-direction
export using Direction = Css::Direction;

// https://drafts.csswg.org/css-writing-modes-4/#logical-directions
export enum struct LogicalSide {
    BLOCK_START,
    BLOCK_END,
    INLINE_START,
    INLINE_END,
};

// https://drafts.csswg.org/css-writing-modes-4/#physical-direction
export enum struct PhysicalSide {
    TOP,
    RIGHT,
    BOTTOM,
    LEFT,
};

// https://drafts.csswg.org/css-writing-modes-4/#block-flow
export bool isHorizontalWritingMode(WritingMode writingMode) {
    return writingMode == Keywords::HORIZONTAL_TB;
}

// https://drafts.csswg.org/css-writing-modes-4/#logical-to-physical
export PhysicalSide toPhysicalSide(LogicalSide side, WritingMode writingMode, Direction direction) {
    bool rtl = direction == Keywords::RTL;

    if (isHorizontalWritingMode(writingMode)) {
        switch (side) {
        case LogicalSide::BLOCK_START:
            return PhysicalSide::TOP;
        case LogicalSide::BLOCK_END:
            return PhysicalSide::BOTTOM;
        case LogicalSide::INLINE_START:
            return rtl ? PhysicalSide::RIGHT : PhysicalSide::LEFT;
        case LogicalSide::INLINE_END:
            return rtl ? PhysicalSide::LEFT : PhysicalSide::RIGHT;
        }
        unreachable();
    }

    bool blockFromRight = writingMode == Keywords::VERTICAL_RL or
                          writingMode == Keywords::SIDEWAYS_RL;
    bool inlineFromBottom = (writingMode == Keywords::SIDEWAYS_LR) != rtl;

    switch (side) {
    case LogicalSide::BLOCK_START:
        return blockFromRight ? PhysicalSide::RIGHT : PhysicalSide::LEFT;
    case LogicalSide::BLOCK_END:
        return blockFromRight ? PhysicalSide::LEFT : PhysicalSide::RIGHT;
    case LogicalSide::INLINE_START:
        return inlineFromBottom ? PhysicalSide::BOTTOM : PhysicalSide::TOP;
    case LogicalSide::INLINE_END:
        return inlineFromBottom ? PhysicalSide::TOP : PhysicalSide::BOTTOM;
    }
    unreachable();
}

// https://drafts.csswg.org/css-logical/#border-radius-properties
export enum struct LogicalCorner {
    START_START,
    START_END,
    END_START,
    END_END,
};

// https://drafts.csswg.org/css-backgrounds/#border-radius
export enum struct PhysicalCorner {
    TOP_LEFT,
    TOP_RIGHT,
    BOTTOM_RIGHT,
    BOTTOM_LEFT,
};

// https://drafts.csswg.org/css-logical/#border-radius-properties
export PhysicalCorner toPhysicalCorner(LogicalCorner corner, WritingMode writingMode, Direction direction) {
    bool blockStart = corner == LogicalCorner::START_START or corner == LogicalCorner::START_END;
    bool inlineStart = corner == LogicalCorner::START_START or corner == LogicalCorner::END_START;

    auto blockSide = toPhysicalSide(blockStart ? LogicalSide::BLOCK_START : LogicalSide::BLOCK_END, writingMode, direction);
    auto inlineSide = toPhysicalSide(inlineStart ? LogicalSide::INLINE_START : LogicalSide::INLINE_END, writingMode, direction);

    bool top = blockSide == PhysicalSide::TOP or inlineSide == PhysicalSide::TOP;
    bool left = blockSide == PhysicalSide::LEFT or inlineSide == PhysicalSide::LEFT;

    if (top)
        return left ? PhysicalCorner::TOP_LEFT : PhysicalCorner::TOP_RIGHT;
    return left ? PhysicalCorner::BOTTOM_LEFT : PhysicalCorner::BOTTOM_RIGHT;
}

// https://drafts.csswg.org/css-writing-modes-4/#physical-direction
export template <typename T>
T const& physicalInset(Math::Insets<T> const& insets, PhysicalSide side) {
    switch (side) {
    case PhysicalSide::TOP:
        return insets.top;
    case PhysicalSide::RIGHT:
        return insets.end;
    case PhysicalSide::BOTTOM:
        return insets.bottom;
    case PhysicalSide::LEFT:
        return insets.start;
    }
    unreachable();
}

// https://drafts.csswg.org/css-writing-modes-4/#logical-to-physical
export template <typename T>
T const& logicalInset(Math::Insets<T> const& insets, LogicalSide side, WritingMode writingMode, Direction direction) {
    return physicalInset(insets, toPhysicalSide(side, writingMode, direction));
}

} // namespace Vaev::Style

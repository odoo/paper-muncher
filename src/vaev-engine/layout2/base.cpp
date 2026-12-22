export module Vaev.Engine:layout2.base;

import :layout;

namespace Vaev::Layout2 {

using Au = Layout::Au;
using Vec2Au = Layout::Vec2Au;
using InsetsAu = Layout::InsetsAu;

export enum struct Axis {
    INLINE,
    BLOCK
};

export struct PendingMargin {
    Au positive = 0_au;
    Au negative = 0_au;

    void add(Au value) {
        if (value > 0_au) {
            positive = max(value, positive);
        } else {
            negative = min(value, negative);
        }
    }

    Au sum() const {
        return positive + negative;
    }

    void repr(Io::Emit& e) const {
        e("(pendingMargin pos={} neg={})", positive, negative);
    }
};

export template <typename T>
struct LogicalSize {
    T inline_;
    T block;

    LogicalSize transpose() const {
        return {block, inline_};
    }

    static LogicalSize fromPhysical(Math::Vec2<T> physical, Style::WritingMode writingMode) {
        if (writingMode == Keywords::HORIZONTAL_TB) {
            return {physical.width, physical.height};
        } else {
            return {physical.height, physical.width};
        }
    }

    Math::Vec2<T> toPhysical(Style::WritingMode writingMode) const {
        if (writingMode == Keywords::HORIZONTAL_TB) {
            return Math::Vec2<T>{inline_, block};
        } else {
            return Math::Vec2<T>{block, inline_};
        }
    }

    T const& get(Axis axis) const {
        if (axis == Axis::INLINE)
            return inline_;
        else
            return block;
    }

    void repr(Io::Emit& e) const {
        e("(logicalSize {} {})", inline_, block);
    }
};

export template <typename T>
struct LogicalInsets {
    T inlineStart;
    T inlineEnd;
    T blockStart;
    T blockEnd;

    static LogicalInsets all(T const& value) {
        return {value, value, value, value};
    }

    T sum() const {
        return inlineStart + inlineEnd + blockStart + blockEnd;
    }

    T sum(Axis axis) const {
        if (axis == Axis::INLINE)
            return inlineStart + inlineEnd;
        else
            return blockStart + blockEnd;
    }

    constexpr auto map(auto f) const {
        using U = decltype(f(inlineStart));
        return LogicalInsets<U>{
            f(inlineStart),
            f(inlineEnd),
            f(blockStart),
            f(blockEnd),
        };
    }

    // https://drafts.csswg.org/css-writing-modes-3/#logical-to-physical
    static LogicalInsets fromPhysical(Math::Insets<T> const& physical, Style::WritingMode writingMode, Style::Direction direction) {
        auto const& top = physical.top;
        auto const& right = physical.end;
        auto const& bottom = physical.bottom;
        auto const& left = physical.start;

        if (writingMode == Keywords::HORIZONTAL_TB and direction == Keywords::LTR) {
            return LogicalInsets{top, right, bottom, left};
        } else if (writingMode == Keywords::HORIZONTAL_TB and direction == Keywords::RTL) {
            return LogicalInsets{top, left, bottom, right};
        } else if (writingMode == Keywords::VERTICAL_RL and direction == Keywords::LTR) {
            return LogicalInsets{right, bottom, left, top};
        } else if (writingMode == Keywords::VERTICAL_RL and direction == Keywords::RTL) {
            return LogicalInsets{right, top, left, bottom};
        } else if (writingMode == Keywords::VERTICAL_LR and direction == Keywords::LTR) {
            return LogicalInsets{left, bottom, right, top};
        } else if (writingMode == Keywords::VERTICAL_LR and direction == Keywords::RTL) {
            return LogicalInsets{left, top, right, bottom};
        } else {
            logWarn("unsupported (writing-mode,direction): ({},{})", writingMode, direction);
            return LogicalInsets{top, right, bottom, left};
        }
    }

    // https://drafts.csswg.org/css-writing-modes-3/#logical-to-physical
    Math::Insets<T> toPhysical(Style::WritingMode writingMode, Style::Direction direction) const {
        if (writingMode == Keywords::HORIZONTAL_TB and direction == Keywords::LTR) {
            return Math::Insets{blockStart, inlineEnd, blockEnd, inlineStart};
        } else if (writingMode == Keywords::HORIZONTAL_TB and direction == Keywords::RTL) {
            return Math::Insets{blockStart, inlineStart, blockEnd, inlineEnd};
        } else if (writingMode == Keywords::VERTICAL_RL and direction == Keywords::LTR) {
            return Math::Insets{inlineStart, blockStart, inlineEnd, blockEnd};
        } else if (writingMode == Keywords::VERTICAL_RL and direction == Keywords::RTL) {
            return Math::Insets{inlineEnd, blockStart, inlineStart, blockEnd};
        } else if (writingMode == Keywords::VERTICAL_LR and direction == Keywords::LTR) {
            return Math::Insets{inlineStart, blockEnd, inlineEnd, blockStart};
        } else if (writingMode == Keywords::VERTICAL_LR and direction == Keywords::RTL) {
            return Math::Insets{inlineEnd, blockEnd, inlineStart, blockStart};
        } else {
            logWarn("unsupported (writing-mode,direction): ({},{})", writingMode, direction);
            return Math::Insets{blockStart, inlineEnd, blockEnd, inlineStart};
        }
    }

    void repr(Io::Emit& e) const {
        e("(logicalInsets inlineStart={} inlineEnd={} blockStart={} blockEnd={})", inlineStart, inlineEnd, blockStart, blockEnd);
    }
};

}


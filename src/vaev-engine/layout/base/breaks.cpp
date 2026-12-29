export module Vaev.Engine:layout.breaks;

import Karm.Core;
import Karm.Gfx;
import Karm.Math;

import :layout.box;
import :layout.length;

using namespace Karm;

namespace Vaev::Layout {

// MARK: Fragmentainer ---------------------------------------------------------

// https://www.w3.org/TR/css-break-3/#fragmentainer
// https://www.w3.org/TR/css-break-3/#fragmentation-context
export struct Fragmentainer {
    Vec2Au _size;
    Au _blockStart = 0_au;         //< Block position of the fragmentainer's start, in the same space as the layout positions
    bool _isDiscoveryMode = false; //< Are we looking for suitable breakpoints?
    usize _monolithicCount = 0;    //< How deep we are in a monolithic box

    Fragmentainer(Vec2Au currSize = Vec2Au::MAX, Au blockStart = 0_au)
        : _size(currSize), _blockStart(blockStart) {}

    Vec2Au size() const { return _size; }

    void enterDiscovery() { _isDiscoveryMode = true; }

    void leaveDiscovery() { _isDiscoveryMode = false; }

    bool isDiscoveryMode() const {
        return allowBreak() and _isDiscoveryMode;
    }

    bool isMonolithicBox() const {
        return _monolithicCount != 0;
    }

    void enterMonolithicBox() {
        _monolithicCount++;
    }

    void leaveMonolithicBox() {
        _monolithicCount--;
    }

    bool hasInfiniteDimensions() const {
        return _size == Vec2Au::MAX;
    }

    bool allowBreak() const {
        return not hasInfiniteDimensions() and not isMonolithicBox();
    }

    // https://www.w3.org/TR/css-break-3/#unforced-breaks
    bool acceptsFit(Au verticalPosition, Au verticalSize, Au pendingVerticalSizes, bool atFragmentainerStart) const {
        // However, the UA must not break at the top of the page, i.e. it must place at least some content on each
        // fragmentainer, so that each fragmentainer has a non-zero amount of content, in order to guarantee progress
        // through the content.
        if (atFragmentainerStart)
            return true;

        // TODO: consider apply this check only when in discovery mode
        return verticalPosition - _blockStart + verticalSize + pendingVerticalSizes <= _size.y;
    }

    Au leftVerticalSpace(Au verticalPosition, Au pendingVerticalSizes) const {
        return _size.y - (verticalPosition - _blockStart) - pendingVerticalSizes;
    }
};

// MARK: Breakpoint ------------------------------------------------------------

// TODO: consider adding classification for breakpoints, what would make appeal computing easier and less error prone
export struct Breakpoint {
    enum struct Appeal : u8 {
        EMPTY = 0,
        OVERFLOW = 1,
        AVOID = 2,
        CLASS_B = 3,
        FORCED = 4,
        MAX = Limits<u8>::MAX
    };

    enum struct Advance {
        DONT, // keeping children
        WITH_CHILDREN,
        WITHOUT_CHILDREN
    };

    usize endIdx = 0;
    Appeal appeal = Appeal::EMPTY;
    Vec<Opt<Breakpoint>> children = {};
    Advance advance = Advance::WITHOUT_CHILDREN;
    bool completelyLaidOut = false;

    static Breakpoint bottomOfMonolithicBox(Box& box) {
        // NOTE: The breakpoints of inline content are between its lines.
        auto prose = box.content.is<Rc<Gfx::Prose>>();
        return {
            .endIdx = prose ? (*prose)->_lines.len() : box.children().len(),
            .appeal = Breakpoint::Appeal::CLASS_B,
            .advance = Breakpoint::Advance::WITHOUT_CHILDREN,
            .completelyLaidOut = true,
        };
    }

    static Breakpoint forced(usize endIdx) {
        return {
            .endIdx = endIdx,
            // since this is a FORCED break, it will have maximum appeal
            .appeal = Appeal::FORCED,
            .advance = Advance::WITHOUT_CHILDREN,
        };
    }

    static Breakpoint fromChild(Breakpoint&& childBreakpoint, usize endIdx, bool isAvoid) {
        Breakpoint b{
            .endIdx = endIdx,
            .appeal = childBreakpoint.appeal,
            .children = {Some(std::move(childBreakpoint))},
            .advance = Advance::DONT,
        };

        // NOTE: Avoiding a break must not make an overflow more appealing.
        if (isAvoid)
            b.appeal = min(b.appeal, Appeal::AVOID);

        return b;
    }

    static Opt<Breakpoint> fromChildren(Vec<Opt<Breakpoint>> childrenBreakpoints, usize endIdx, bool isAvoid, bool advance) {
        Appeal appeal = Appeal::MAX;
        for (auto& breakpoint : childrenBreakpoints) {
            if (not breakpoint)
                continue;
            appeal = min(appeal, breakpoint.expect().appeal);
        }

        // NOTE: When no child has a breakpoint, there is no breakpoint inside of them either.
        if (appeal == Appeal::MAX)
            return NONE;

        Breakpoint b{
            .endIdx = endIdx,
            .appeal = appeal,
            .children = {std::move(childrenBreakpoints)},
            .advance = advance ? Advance::WITH_CHILDREN : Advance::DONT
        };

        // NOTE: Avoiding a break must not make an overflow more appealing.
        if (isAvoid)
            b.appeal = min(b.appeal, Appeal::AVOID);

        return Some(std::move(b));
    }

    static Breakpoint classB(usize endIdx, bool isAvoid) {
        Breakpoint b{
            .endIdx = endIdx,
            .appeal = isAvoid ? Appeal::AVOID : Appeal::CLASS_B,
            .advance = Advance::WITHOUT_CHILDREN
        };

        return b;
    }

    static Breakpoint startOfDocument() {
        return {
            .endIdx = 0,
            .advance = Advance::WITHOUT_CHILDREN
        };
    }

    static Breakpoint overflow() {
        // this is a placeholder breakpoint and should be overriden
        return {
            .endIdx = 0,
            .appeal = Appeal::OVERFLOW,
            .advance = Advance::DONT
        };
    }

    Breakpoint& withAppeal(Appeal a) {
        appeal = a;
        return *this;
    }

    void overrideIfBetter(Breakpoint&& other) {
        // in case of overflows, we need the earliest breakpoint possible
        if (appeal == Appeal::OVERFLOW and other.appeal == Appeal::OVERFLOW)
            return;

        if (appeal <= other.appeal)
            *this = std::move(other);
    }

    bool operator==(Breakpoint const& other) const {
        if (endIdx != other.endIdx or
            appeal != other.appeal or
            advance != other.advance or
            completelyLaidOut != other.completelyLaidOut or
            children.len() != other.children.len())
            return false;

        for (usize i = 0; i < children.len(); ++i) {
            if (bool(children[i]) != bool(other.children[i]))
                return false;
            if (children[i] and not(children[i].expect() == other.children[i].expect()))
                return false;
        }

        return true;
    }

    void repr(Io::Emit& e) const {
        e("(end: {} appeal: {} advance case: {}", endIdx, appeal, advance);
        if (children.len() == 0)
            e("; no child)");
        else
            e("; children : {})", children);
    }
};

export struct BreakpointTraverser {
    MutCursor<Breakpoint> prevIteration, currIteration;

    BreakpointTraverser(
        MutCursor<Breakpoint> prev = nullptr,
        MutCursor<Breakpoint> curr = nullptr
    ) : prevIteration(prev), currIteration(curr) {}

    bool isDeactivated() {
        return prevIteration == nullptr and currIteration == nullptr;
    }

    MutCursor<Breakpoint> traversePrev(usize i, usize j) {
        if (prevIteration and prevIteration->children.len() > 0 and
            (i + 1 == prevIteration->endIdx or
             (prevIteration->advance == Breakpoint::Advance::WITH_CHILDREN and i == prevIteration->endIdx))) {
            if (prevIteration->children[j])
                return &prevIteration->children[j].expect();
        }
        return nullptr;
    }

    MutCursor<Breakpoint> traverseCurr(usize i, usize j) {
        if (currIteration and currIteration->children.len() > 0 and i + 1 == currIteration->endIdx) {
            if (currIteration->children[j])
                return &currIteration->children[j].expect();
        }
        return nullptr;
    }

    BreakpointTraverser traverseInsideUsingIthChildToJthParallelFlow(usize i, usize j) {
        BreakpointTraverser deeperBPT;
        deeperBPT.prevIteration = traversePrev(i, j);
        deeperBPT.currIteration = traverseCurr(i, j);
        return deeperBPT;
    }

    BreakpointTraverser traverseInsideUsingIthChild(usize i) {
        return traverseInsideUsingIthChildToJthParallelFlow(i, 0);
    }

    Opt<usize> getStart() {
        if (prevIteration == nullptr)
            return NONE;
        // NOTE: Nothing was laid out before an overflow.
        if (prevIteration->endIdx == 0)
            return Some(0uz);
        return Some(prevIteration->endIdx - (prevIteration->advance == Breakpoint::Advance::DONT));
    }

    Opt<usize> getEnd() {
        if (currIteration == nullptr)
            return NONE;
        return Some(currIteration->endIdx);
    }
};

} // namespace Vaev::Layout

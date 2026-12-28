export module Vaev.Engine:layout.replaced;

import Karm.Core;
import Karm.Gfx;
import Karm.Math;

import :layout.base;
import :layout.layout;

namespace Vaev::Layout {

struct ReplacedFormatingContext : FormatingContext {
    Output run(Box& box, Input input, [[maybe_unused]] usize startAt, [[maybe_unused]] Opt<usize> stopAt) override {
        auto fragBuilder = FragmentBuilder{box};

        // NOTE: Must be checked before entering the monolithic box, breaks are never allowed inside of it.
        bool isDiscoveryMode = input.fragmentainer->isDiscoveryMode();

        input.fragmentainer->enterMonolithicBox();
        Defer _ = [&] {
            input.fragmentainer->leaveMonolithicBox();
        };

        Vec2Au size = {};

        if (auto image = box.content.is<Gfx::Snapshot>()) {
            auto naturalSize = image->size().cast<Au>();

            auto naturalDimensions = ObjectNaturalDimensions{
                .size = {Some(naturalSize.width), Some(naturalSize.height)},
                .aspectRatio = Some(naturalSize.width / naturalSize.height),
            };

            auto specifiedSize = resolvePreferredSize(*box.style, input.containingBlock);
            auto tentativeSize = resolveObjectDefaultSizing(naturalDimensions, specifiedSize);
            size = applyReplacedMinMaxSizeConstraints(*box.style, tentativeSize, input.containingBlock, specifiedSize);
        } else {
            panic("unsupported replaced content");
        }

        if (isDiscoveryMode and
            not input.fragmentainer->acceptsFit(
                input.position.y,
                size.y,
                input.pendingVerticalSizes,
                input.atFragmentainerStart
            )) {

            return {
                .fragment = fragBuilder.buildBoxFromInput(input, {}),
                .size = {},
                .completelyLaidOut = false,
                .breakpoint = Some(Breakpoint::overflow()),
                .firstBaselineSet = BaselinePositionsSet::fromSinglePosition(size.y),
                .lastBaselineSet = BaselinePositionsSet::fromSinglePosition(size.y),
            };
        }

        return {
            .fragment = fragBuilder.buildBoxFromInput(input, size),
            .size = size,
            .completelyLaidOut = true,
            .breakpoint = Some(Breakpoint::bottomOfMonolithicBox(box)),
            .firstBaselineSet = BaselinePositionsSet::fromSinglePosition(size.y),
            .lastBaselineSet = BaselinePositionsSet::fromSinglePosition(size.y),
        };
    }
};

export Rc<FormatingContext> constructReplacedFormatingContext(Box&) {
    return makeRc<ReplacedFormatingContext>();
}

} // namespace Vaev::Layout

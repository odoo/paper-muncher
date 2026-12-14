module;

#include <karm/macros>

export module Vaev.Engine:webview;

import Karm.Gc;
import Karm.Gfx;
import Karm.Logger;
import Karm.Math;

import :dom.document;
import :driver.print;
import :layout;
import :loader.loader;
import :paint;
import :style;
import :style.values;

using namespace Karm;

namespace Vaev {

static auto dumpFragments = Debug::Flag::debug("web-fragments"s, "Dump the constructed fragments"s);
static auto dumpStacking = Debug::Flag::debug("web-stacking"s, "Dump the stacking context tree"s);

export struct RenderResult {
    Rc<Layout::Fragment> fragments;
    Rc<Paint::StackingContext> stacking;
    Layout::Vec2Au viewport;
    Opt<Rc<Layout::Box>> pageBoxTree = NONE;
};

export struct WebView {
    mutable Gc::Heap _heap;
    Rc<Loader::ResourceLoader> _loader;
    Style::DisplayArea _area = {};
    Style::ViewerPrefs _prefs = {};

    Gc::Ptr<Dom::Document> _document = nullptr;

    Opt<Rc<Layout::Box>> _boxTree = NONE;
    Vec<RenderResult> _renderResults;
    Style::CounterSet _initialCounterSet = {};

    WebView(Rc<Loader::ResourceLoader> loader)
        : _loader(std::move(loader)) {}

    static Rc<WebView> create(Rc<Loader::ResourceLoader> loader = Loader::ResourceLoader::create()) {
        return makeRc<WebView>(std::move(loader));
    }

    Loader::ResourceLoader& loader() {
        return *_loader;
    }

    void changeArea(Style::DisplayArea area) {
        if (_area != area) {
            _area = area;
            invalidateRender();
        }
    }

    void changePrefs(Style::ViewerPrefs prefs) {
        if (_prefs != prefs) {
            _prefs = prefs;
            invalidateRender();
        }
    }

    void changeInitialCounterSet(Style::CounterSet counterSet) {
        _initialCounterSet = std::move(counterSet);
        invalidateRender();
    }

    Async::Task<> loadLocationAsync(Ref::Url url, Ref::Uti intent, Async::CancellationToken ct) {
        if (intent == Ref::Uti::PUBLIC_OPEN) {
            _document = co_trya$(
                Loader::fetchDocumentAsync(
                    _heap, *_loader, url, ct
                )
            );

            for (auto const& rule : _document->pageContext.styleSheet()->rules) {
                logInfo("Generated rule:\n{}", Style::serialize(rule));
            }
        } else if (intent == Ref::Uti::PUBLIC_MODIFY) {
            _document = co_trya$(Loader::viewSourceAsync(_heap, *_loader, url, ct));
        } else {
            co_return Error::invalidInput("unsupported intent");
        }

        invalidateRender();
        co_return Ok();
    }

    [[clang::coro_wrapper]]
    Async::Task<> refreshAsync(Async::CancellationToken ct) {
        return loadLocationAsync(document()->url(), Ref::Uti::PUBLIC_OPEN, ct);
    }

    Ref::Url location() const {
        return _document.upgrade()->url();
    }

    Gc::Ptr<Dom::Document> document() const {
        return _document;
    }

    MutSlice<RenderResult> ensureRender() {
        if (!isEmpty(_renderResults))
            return _renderResults;

        computeStyle();
        _boxTree = Some(makeRc<Layout::Box>(Layout::buildDocument(_document.upgrade())));

        // https://drafts.csswg.org/mediaqueries/#mf-overflow-block
        // Media that match none or scroll are said to be continuous media,
        // while those that match paged are said to be paged media
        if (_area.overflowBlock != Keywords::PAGED) {
            _document->pageContext.dom = nullptr;

            Layout::Fragmentainer fragmentainer;

            auto viewport = Layout::resolve(_area.viewport);
            auto layout = Layout::layoutRoot(
                *_boxTree.expect(),
                {
                    .fragmentainer = Some(fragmentainer),
                    .generateFragment = true,
                    .knownSize = {Some(viewport.width), NONE},
                    .availableSpace = {viewport.width, 0_au},
                    .containingBlock = viewport,
                }
            );

            auto stacking = Paint::StackingContext::establishStackingContext(layout.fragment.expect());

            if (dumpFragments)
                logDebugIf(dumpFragments, "fragments: {}", *layout.fragment);

            if (dumpStacking)
                logDebugIf(dumpStacking, "stacking: {}", stacking);

            _renderResults.clear();
            _renderResults.pushBack(RenderResult{*layout.fragment, std::move(stacking), viewport});
        } else {
            auto doc = _heap.alloc<Dom::DocumentFragment>();

            Style::Computer computer{
                {},
                _heap,
                _area,
                _prefs,
                _document->registeredPropertySet,
                _document->pageContext._styleSheets,
                _document->fontDatabase,
            };
            computer.build();

            struct PageInfo {
                Gc::Ref<Dom::Element> element;
                Layout::Breakpoint breakpoint;
                Layout::RectAu pageContent;
                Layout::Vec2Au pageSize;
                Layout::UsedSpacings usedSpacings;
            };

            auto startOfDocument = Layout::Breakpoint::startOfDocument();
            Vec<PageInfo> pageInfos;

            usize pageNumber = 1;
            while (true) {
                auto pageEl = _heap.alloc<Dom::Element>(NonStandard::PAGE_TAG);
                pageEl->pageNumber = pageNumber++;

                doc->appendChild(pageEl);

                auto pageSubject = Style::MatchSubject{pageEl};
                auto style = computer.computeValues(*_document->documentElement()->computedValues(), pageSubject);
                pageEl->_computedValues = Some(style);

                for (usize i = 0; i < enumLen<Style::PageArea>(); i++) {
                    auto marginSubject = pageSubject.withPseudoElement(Style::pageAreaPseudoElement(static_cast<Style::PageArea>(i)));
                    computer.generatePseudoElement(*pageEl->computedValues(), marginSubject);
                }

                auto pageSize = style->page->size.visit(
                    [&](Keywords::Auto) -> Layout::Vec2Au {
                        return Layout::resolve(_area.viewport);
                    },
                    [&](Pair<Style::Px> const& size) -> Layout::Vec2Au {
                        return {Layout::resolve(size.v0), Layout::resolve(size.v1)};
                    }
                );

                // https://drafts.csswg.org/css-page/#page-properties
                // Percentage values on the margin and padding properties are relative to the dimensions of the containing
                // block. For right and left values, percentages are relative to the width of the containing block; for top and
                // bottom values, percentages are relative to the height of the containing block.

                auto resolvePageMargin = [](Style::Margin const& margin, Layout::Au percentBasis) {
                    return margin.visit(
                        [](Keywords::Auto) {
                            // FIXME: Use layout2 infra to solve the equation 'auto' margins.
                            return 0_au;
                        },
                        [&](Style::PxPercent const& calc) {
                            return Layout::resolve(calc, percentBasis);
                        }
                    );
                };

                auto margins = Layout::InsetsAu{
                    resolvePageMargin(style->margin->top, pageSize.height),
                    resolvePageMargin(style->margin->end, pageSize.width),
                    resolvePageMargin(style->margin->bottom, pageSize.height),
                    resolvePageMargin(style->margin->start, pageSize.width),
                };

                auto paddings = Layout::InsetsAu{
                    Layout::resolve(style->padding->top, pageSize.height),
                    Layout::resolve(style->padding->end, pageSize.width),
                    Layout::resolve(style->padding->bottom, pageSize.height),
                    Layout::resolve(style->padding->start, pageSize.width),
                };

                auto borders = Layout::InsetsAu{
                    Layout::resolve(style->borders->top.width),
                    Layout::resolve(style->borders->end.width),
                    Layout::resolve(style->borders->bottom.width),
                    Layout::resolve(style->borders->start.width),
                };

                auto usedSpacings = Layout::UsedSpacings{
                    .padding = paddings,
                    .borders = borders,
                    .margin = margins,
                };

                auto pageContent = Layout::RectAu{pageSize}.shrink(margins).shrink(paddings).shrink(borders);
                auto fragmentainer = Layout::Fragmentainer{pageContent.height, pageContent.top()};

                fragmentainer.enterDiscovery();

                auto outDiscovery = Layout::layoutContentBox(
                    *_boxTree.expect(),
                    {
                        .fragmentainer = Some(fragmentainer),
                        .usedSpacings = usedSpacings,
                        .knownSize = {Some(pageContent.width), NONE},
                        .position = pageContent.topStart(),
                        .availableSpace = pageContent.size(),
                        .containingBlock = pageContent.size(),
                        .pageNumber = pageNumber,
                        .breakpointTraverser = Layout::BreakpointTraverser(
                            pageInfos ? &last(pageInfos).breakpoint : &startOfDocument
                        ),
                        .atFragmentainerStart = true,
                    }
                );

                fragmentainer.leaveDiscovery();

                auto breakpoint =
                    outDiscovery.completelyLaidOut
                        ? Layout::Breakpoint::classB(1, false)
                        : outDiscovery.breakpoint.expect();

                if (pageInfos and breakpoint == last(pageInfos).breakpoint)
                    panic("pagination made no progress");

                pageInfos.pushBack(PageInfo{
                    .element = pageEl,
                    .breakpoint = std::move(breakpoint),
                    .pageContent = pageContent,
                    .pageSize = pageSize,
                    .usedSpacings = usedSpacings,
                });

                if (outDiscovery.completelyLaidOut)
                    break;
            }

            for (auto& [infos, i] : iter(pageInfos) | Index()) {
                auto fragmentainer = Layout::Fragmentainer{infos.pageContent.height, infos.pageContent.top()};

                auto runningPositionMap = Layout::RunningPositionMap{};

                auto output = Layout::layoutContentBox(
                    *_boxTree.expect(),
                    {
                        .fragmentainer = Some(fragmentainer),
                        .generateFragment = true,
                        .usedSpacings = infos.usedSpacings,
                        .knownSize = {Some(infos.pageContent.width), NONE},
                        .position = infos.pageContent.topStart(),
                        .availableSpace = infos.pageContent.size(),
                        .containingBlock = infos.pageContent.size(),
                        .runningPosition = &runningPositionMap,
                        .pageNumber = i + 1,
                        .breakpointTraverser = Layout::BreakpointTraverser{
                            i == 0 ? &startOfDocument : &pageInfos[i - 1].breakpoint,
                            &infos.breakpoint,
                        },
                        .atFragmentainerStart = true,
                    }
                );

                auto pageBoxTree = makeRc<Layout::Box>(Layout::buildElement(infos.element));

                logInfo("{}", pageBoxTree);

                auto rootFrag = Layout::FragmentBuilder{*pageBoxTree}.buildBox(
                    infos.pageContent.topStart(),
                    infos.pageContent.size(),
                    infos.usedSpacings
                );
                auto stacking = makeRc<Paint::StackingContext>(rootFrag);

                // auto contentStacking = Paint::StackingContext::establishStackingContext(output.fragment.expect());

                stacking->addStackingLayer(Paint::PaintingOrder::IN_FLOW, 0, output.fragment.expect());

                _renderResults.pushBack(RenderResult{
                    .fragments = *output.fragment,
                    .stacking = stacking,
                    .viewport = infos.pageSize,
                    .pageBoxTree = Some(pageBoxTree),
                });
            }

            _document->pageContext.dom = doc;
        }

        return _renderResults;
    }

    void computeStyle() {
        Style::Computer computer{
            {Style::Computer::MPC, Style::Computer::ANCESTOR_FILTER},
            _heap,
            _area,
            _prefs,
            _document->registeredPropertySet,
            *_document->styleSheets,
            _document->fontDatabase,
        };
        computer.build();
        computer.styleDocument(*_document, _initialCounterSet);
    }

    void invalidateRender() {
        _renderResults.clear();
    }

    Layout::RectAu scrollableOverflow() {
        return ensureRender()[0].stacking->scrollableOverflow();
    }

    Layout::RectAu borderBox(usize index = 0) {
        return ensureRender()[index].fragments->borderBox();
    }

    Gfx::Snapshot snapshot(usize index = 0) {
        Gfx::Snapshot::Recorder snapshot{_area.deviceSize().ceili()};
        ensureRender()[index].stacking->paintRoot(snapshot);
        return snapshot.finalize();
    }

    Rc<Gfx::Image> rasterize(usize index = 0) {
        auto image = Gfx::Image::alloc(_area.deviceSize().ceili());
        Gfx::CpuCanvas canvas;
        canvas.begin(image->mutPixels());
        ensureRender()[index].stacking->paintRoot(canvas);
        canvas.end();
        return image;
    }

    Rc<Layout::Fragment> hittest(Math::Vec2f at, usize index = 0) {
        auto stacking = ensureRender()[index].stacking;
        return stacking->hitest(at, {}).unwrapOr(stacking->fragment);
    }

    void paint(Gfx::Canvas& canvas, usize index = 0) {
        ensureRender()[index].stacking->paintRoot(canvas);
    }
};

} // namespace Vaev

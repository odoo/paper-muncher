module;

#include <karm/macros>

export module Vaev.Engine:webview;

import Karm.Gc;
import Karm.Gfx;
import Karm.Logger;
import Karm.Math;

import :dom.document;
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
    Opt<Rc<Layout::Box>> headerBoxTree = NONE;
    Opt<Rc<Layout::Box>> footerBoxTree = NONE;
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

    Async::Task<> loadHeaderAsync(Ref::Url url, Async::CancellationToken ct) {
        if (not _document)
            co_return Error::other("document is not loaded");

        _document->pageContext.header = co_trya$(
            Loader::fetchDocumentAsync(
                _heap, *_loader, url, ct
            )
        );

        Style::Computer computer{
            {Style::Computer::MPC, Style::Computer::ANCESTOR_FILTER},
            _heap,
            _area,
            _prefs,
            _document->pageContext.header->registeredPropertySet,
            *_document->pageContext.header->styleSheets,
            _document->pageContext.header->fontDatabase,
        };
        computer.build();
        computer.styleDocument(*_document->pageContext.header, _initialCounterSet);

        invalidateRender();
        co_return Ok();
    }

    Async::Task<> loadFooterAsync(Ref::Url url, Async::CancellationToken ct) {
        if (not _document)
            co_return Error::other("document is not loaded");

        _document->pageContext.footer = co_trya$(
            Loader::fetchDocumentAsync(
                _heap, *_loader, url, ct
            )
        );

        Style::Computer computer{
            {Style::Computer::MPC, Style::Computer::ANCESTOR_FILTER},
            _heap,
            _area,
            _prefs,
            _document->pageContext.footer->registeredPropertySet,
            *_document->pageContext.footer->styleSheets,
            _document->pageContext.footer->fontDatabase,
        };
        computer.build();
        computer.styleDocument(*_document->pageContext.footer, _initialCounterSet);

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

            Map<Layout::Vec2Au, Layout::Vec2Au> headerSizeMemo;
            Map<Layout::Vec2Au, Layout::Vec2Au> footerSizeMemo;

            Opt<Rc<Layout::Box>> headerBoxTree = NONE;
            if (_document->pageContext.header)
                headerBoxTree = Some(makeRc<Layout::Box>(Layout::buildDocument(_document->pageContext.header.upgrade())));

            Opt<Rc<Layout::Box>> footerBoxTree = NONE;
            if (_document->pageContext.footer)
                footerBoxTree = Some(makeRc<Layout::Box>(Layout::buildDocument(_document->pageContext.footer.upgrade())));

            auto const decorationSize = [](Math::Vec2Au pageArea, Layout::Box& tree, Map<Math::Vec2Au, Layout::Vec2Au>& cache) -> Math::Vec2Au {
                if (auto [size] = cache.lookup(pageArea.width)) {
                    return size;
                }

                Layout::Fragmentainer fragmentainer;
                auto layout = Layout::layoutRoot(
                    tree,
                    {
                        .fragmentainer = Some(fragmentainer),
                        .generateFragment = false,
                        .knownSize = {Some(pageArea.width), NONE},
                        .availableSpace = {pageArea.width, 0_au},
                        .containingBlock = pageArea,
                    }
                );

                cache.put(pageArea, layout.size);
                return layout.size;
            };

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
                Layout::RectAu pageArea;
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

                auto margins = Layout::computeMarginsForPage(*style, pageSize);
                auto paddings = Layout::computePaddingsInPageContext(*style, pageSize);
                auto borders = Layout::computeBordersInPageContext(*style);

                auto usedSpacings = Layout::UsedSpacings{
                    .padding = paddings,
                    .borders = borders,
                    .margin = margins,
                };

                auto pageArea = Layout::RectAu{pageSize}.shrink(margins).shrink(paddings).shrink(borders);

                auto headerFooterInsets = Layout::InsetsAu{};
                if (auto& [tree] = headerBoxTree)
                    headerFooterInsets.top = decorationSize(pageArea.size(), *tree, headerSizeMemo).height;
                if (auto& [tree] = footerBoxTree)
                    headerFooterInsets.bottom = decorationSize(pageArea.size(), *tree, footerSizeMemo).height;

                auto pageContent = pageArea.shrink(headerFooterInsets);

                auto fragmentainer = Layout::Fragmentainer{pageArea.height, pageArea.top()};
                fragmentainer.enterDiscovery();

                auto outDiscovery = Layout::layoutRoot(
                    *_boxTree.expect(),
                    {
                        .fragmentainer = Some(fragmentainer),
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
                    .pageArea = pageArea,
                    .pageSize = pageSize,
                    .usedSpacings = usedSpacings,
                });

                if (outDiscovery.completelyLaidOut)
                    break;
            }

            for (auto& [infos, i] : iter(pageInfos) | Index()) {
                auto& counter = infos.element->counters;
                counter.instantiateCounter(
                    nullptr,
                    {
                        Style::CustomIdent{"page"_sym},
                        false,
                    },
                    static_cast<i64>(i + 1)
                );
                counter.instantiateCounter(
                    nullptr,
                    {
                        Style::CustomIdent{"pages"_sym},
                        false,
                    },
                    static_cast<i64>(pageInfos.len())
                );

                auto fragmentainer = Layout::Fragmentainer{infos.pageContent.height, infos.pageContent.top()};

                auto runningPositionMap = Layout::RunningPositionMap{};

                auto output = Layout::layoutRoot(
                    *_boxTree.expect(),
                    {
                        .fragmentainer = Some(fragmentainer),
                        .generateFragment = true,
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

                auto rootFrag = Layout::FragmentBuilder{*pageBoxTree}.buildBox(
                    infos.pageContent.topStart(),
                    infos.pageContent.size(),
                    infos.usedSpacings
                );
                auto stacking = makeRc<Paint::StackingContext>(rootFrag);

                auto contentStacking = Paint::StackingContext::establishStackingContext(output.fragment.expect());
                contentStacking->canvasArea = Some(infos.pageContent.cast<f64>());
                stacking->addStackingLayer(Paint::PaintingOrder::IN_FLOW, 0, contentStacking);

                if (auto& [tree] = headerBoxTree) {
                    auto size = decorationSize(infos.pageArea.size(), *tree, headerSizeMemo);

                    Layout::Fragmentainer fragmentainer;
                    auto headerOut = Layout::layoutRoot(
                        *tree,
                        {
                            .fragmentainer = Some(fragmentainer),
                            .generateFragment = true,
                            .knownSize = {Some(size.width), Some(size.height)},
                            .position = infos.pageArea.topStart(),
                            .availableSpace = {infos.pageArea.width, 0_au},
                            .containingBlock = infos.pageArea.size(),
                        }
                    );

                    auto headerStacking = Paint::StackingContext::establishStackingContext(headerOut.fragment.expect());
                    headerStacking->canvasArea = Some(Layout::RectAu{infos.pageArea.topStart(), size}.cast<f64>());
                    stacking->addStackingLayer(Paint::PaintingOrder::IN_FLOW, 0, headerStacking);
                }

                if (auto& [tree] = footerBoxTree) {
                    auto size = decorationSize(infos.pageArea.size(), *tree, footerSizeMemo);

                    Layout::Fragmentainer fragmentainer;
                    auto footerOut = Layout::layoutRoot(
                        *tree,
                        {
                            .fragmentainer = Some(fragmentainer),
                            .generateFragment = true,
                            .knownSize = {Some(size.width), Some(size.height)},
                            .position = infos.pageContent.bottomStart(),
                            .availableSpace = {infos.pageArea.width, 0_au},
                            .containingBlock = infos.pageArea.size(),
                        }
                    );

                    auto footerStacking = Paint::StackingContext::establishStackingContext(footerOut.fragment.expect());
                    footerStacking->canvasArea = Some(Layout::RectAu{infos.pageArea.bottomStart(), size}.cast<f64>());
                    stacking->addStackingLayer(Paint::PaintingOrder::IN_FLOW, 0, footerStacking);
                }

                for (auto const& frag : Layout::layoutPageMarginBoxes(*pageBoxTree, infos.pageSize, infos.pageArea)) {
                    auto marginBoxStacking = Paint::StackingContext::establishStackingContext(frag);
                    stacking->addStackingLayer(Paint::PaintingOrder::IN_FLOW, 0, marginBoxStacking);
                }

                _renderResults.pushBack(RenderResult{
                    .fragments = *output.fragment,
                    .stacking = stacking,
                    .viewport = infos.pageSize,
                    .pageBoxTree = Some(pageBoxTree),
                    .headerBoxTree = headerBoxTree,
                    .footerBoxTree = footerBoxTree,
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

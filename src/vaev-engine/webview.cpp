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

            for (auto const& rule: _document->pageContext.styleSheet()->rules) {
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
            _renderResults.pushBack(RenderResult{
                *layout.fragment,
                stacking,
            });
        } else {
            auto doc = _heap.alloc<Dom::DocumentFragment>();

            Style::StyleSheetList stylesheets;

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

            usize pageNumber = 1;
            for (;;) {
                auto pageEl = _heap.alloc<Dom::Element>(NonStandard::PAGE_TAG);
                pageEl->pageNumber = pageNumber++;

                doc->appendChild(pageEl);

                auto pageSubject = Style::MatchSubject{pageEl};
                auto pageStyle = computer.computeValues(*_document->documentElement()->computedValues(), pageSubject);
                pageEl->_computedValues = Some(pageStyle);

                for (usize i = 0; i < enumLen<Style::PageArea>(); i++) {
                    auto marginSubject = pageSubject.withPseudoElement(Style::pageAreaPseudoElement(static_cast<Style::PageArea>(i)));
                    computer.generatePseudoElement(*pageEl->computedValues(), marginSubject);
                }

                // TODO
                break;
            }

            for (auto page : doc->iterChildrenOfType<Dom::Element>()) {
                auto pageBoxTree = Layout::buildElement(page);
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

    // [[clang::coro_wrapper]]
    // Yield<Gfx::Snapshot> print(Print::Settings const& settings, Opt<Driver::PageDecorator&> decorator = NONE) const {
    //     return Driver::print(_heap, _document.upgrade(), settings, _prefs, decorator);
    // }
};

} // namespace Vaev

export module Vaev.View;

import Karm.App;
import Karm.Core;
import Karm.Gfx;
import Karm.Math;
import Karm.Ui;

import Vaev.Engine;

using namespace Karm;
using namespace Karm::Math::Literals;

namespace Vaev::View {

export using DispatchEvent = Ui::Send<Dom::Event&>;

export struct ViewportProps {
    f64 scale = 1.0;
    Opt<Style::ColorScheme> prefersColorScheme = NONE;

    bool wireframe = false;
    Opt<Dom::OriginatingElement> selected = NONE;
};

struct Viewport : Ui::View<Viewport> {
    Rc<WebView> _webview;
    DispatchEvent _dispatchEvent;
    ViewportProps _props;
    Ui::ScrollListener _listener;

    Viewport(Rc<WebView> webview, DispatchEvent dispatchEvent, ViewportProps props)
        : _webview(webview), _dispatchEvent(dispatchEvent), _props(props) {}

    void adopt(Viewport& o) override {
        _listener = o._listener;
    }

    void paint(Gfx::Canvas& g, Layout::RectAu) override {
        g.push();
        g.clip(_listener.containerBound().cast<f64>());
        g.origin((_listener.scroll() + _listener.containerBound().xy).cast<f64>());

        g.scale(_props.scale);
        _webview->paint(g);

        auto render = _webview->ensureRender();

        if (_props.wireframe)
            render[0].stacking->paintWireframe(g, {});
        if (_props.selected)
            render[0].stacking->paintOverlay(g, _props.selected.expect(), _webview->scrollableOverflow().cast<f64>());

        g.pop();

        _listener.paint(g);
    }

    void event(App::Event& event) override {
        if (event.accepted())
            return;

        _listener.listen(*this, event);

        if (auto e = event.is<App::MouseEvent>()) {
            if (e->type == App::MouseEvent::PRESS and
                e->button == App::MouseButton::RIGHT and
                bound().contains(e->pos.cast<Layout::Au>())) {
                auto mousePosition = e->pos.cast<Layout::Au>() - bound().topStart() - _listener.scroll();

                auto hit = _webview->hittest(mousePosition.cast<f64>());
                Dom::MouseEvent domEvent{};
                domEvent.type = Dom::EventType::CONTEXTMENU;
                domEvent.target = hit->originatingElement().map(Dom::EventTarget::fromOriginatingElement);
                domEvent.screen = e->pos - bound().topStart().cast<isize>();
                _dispatchEvent(*this, domEvent);
                event.accept();
            }
        }
    }

    void layout(Layout::RectAu bound) override {
        _listener.updateContainerBound(bound);

        auto prefs = Style::ViewerPrefs::forRender();
        prefs.colorScheme = _props.prefersColorScheme.unwrapOr(Ui::darkMode ? Style::ColorScheme{Keywords::DARK} : Style::ColorScheme{Keywords::LIGHT});
        _webview->changeArea(Style::DisplayArea::forRender(bound.size().cast<f64>(), Style::Dppx{_props.scale}));
        _webview->changePrefs(prefs);

        _listener.updateContentBound(_webview->scrollableOverflow());
        View::layout(bound);
    }

    Math::Vec2Au size(Layout::Vec2Au size, Ui::Hint hint) override {
        if (hint == Ui::Hint::MAX)
            return size;
        return {};
    }
};

export Ui::Child viewport(Rc<WebView> webview, DispatchEvent dispatchEvent, ViewportProps props) {
    return makeRc<Viewport>(webview, dispatchEvent, props);
}

struct PageView : Ui::View<PageView> {
    Rc<WebView> _webview;
    DispatchEvent _dispatchEvent;
    ViewportProps _props;
    usize _index;

    PageView(Rc<WebView> webview, DispatchEvent dispatchEvent, ViewportProps props, usize index)
        : _webview(webview), _dispatchEvent(dispatchEvent), _props(props), _index(index) {}

    void paint(Gfx::Canvas& g, Layout::RectAu) override {
        auto& page = _webview->ensureRender()[_index];

        g.push();
        g.clip(bound().cast<f64>());
        g.origin(bound().topStart().cast<f64>());
        g.scale(_props.scale);

        page.stacking->paintRoot(g);

        if (_props.wireframe)
            page.stacking->paintWireframe(g, {});

        if (_props.selected)
            page.stacking->paintOverlay(g, _props.selected.expect(), Math::Rectf{page.viewport.cast<f64>()});

        g.pop();
    }

    void event(App::Event& event) override {
        if (event.accepted())
            return;

        if (auto e = event.is<App::MouseEvent>()) {
            if (e->type == App::MouseEvent::PRESS and
                e->button == App::MouseButton::RIGHT and
                bound().contains(e->pos.cast<Layout::Au>())) {
                // Screen space -> page space.
                auto mousePosition = e->pos.cast<Layout::Au>() - bound().topStart();
                auto hit = _webview->hittest(mousePosition.cast<f64>() / _props.scale, _index);

                Dom::MouseEvent domEvent{};
                domEvent.type = Dom::EventType::CONTEXTMENU;
                domEvent.target = hit->originatingElement().map(Dom::EventTarget::fromOriginatingElement);
                domEvent.screen = e->pos - bound().topStart().cast<isize>();
                _dispatchEvent(*this, domEvent);
                event.accept();
            }
        }
    }

    Layout::Vec2Au size(Layout::Vec2Au, Ui::Hint) override {
        auto viewport = _webview->ensureRender()[_index].viewport;
        return {viewport.x * _props.scale, viewport.y * _props.scale};
    }
};

export Ui::Child pageView(Rc<WebView> webview, usize index, DispatchEvent dispatchEvent, ViewportProps props) {
    return makeRc<PageView>(webview, dispatchEvent, props, index);
}

export Ui::Child pagedViewport(Rc<WebView> webview, DispatchEvent dispatchEvent, ViewportProps props) {
    Ui::Children pages;
    for (usize i = 0; i < webview->ensureRender().len(); i++) {
        pages.pushBack(
            pageView(webview, i, dispatchEvent, props) |
            Ui::box({
                .borderWidth = 1,
                .borderFill = Some(Ui::GRAY50.withOpacity(0.1)),
                .backgroundFill = Some(Gfx::WHITE),
            })
        );
    }

    return Ui::vflow(
               8_au,
               Math::Align::CENTER,
               std::move(pages)
           ) |
           Ui::insets(32_au) |
           Ui::vscroll();
}

} // namespace Vaev::View

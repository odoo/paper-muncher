export module Vaev.Browser:model;

import Karm.Ref;
import Vaev.Engine;
import :inspect;

using namespace Karm::Literals;
using namespace Karm::Ref::Literals;

namespace Vaev::Browser {

struct Navigate {
    Ref::Url url;
    Ref::Uti action = Ref::Uti::PUBLIC_OPEN;
};

enum struct Status {
    LOADING,
    LOADED,
};

struct State {
    Rc<WebView> webview;
    Status status = Status::LOADED;
    Res<> loadingResult = Ok();
    usize currentIndex = 0;
    Vec<Navigate> history = {};
    InspectState inspect = {};
    String locationInput;

    State(Rc<WebView> webview, bool dev = false)
        : webview{webview},
          history{Navigate{webview->location()}},
          locationInput(webview->location().str()) {
        inspect.visible = dev;
    }

    bool canGoBack() const {
        return currentIndex > 0;
    }

    bool canGoForward() const {
        return currentIndex < history.len() - 1;
    }

    Navigate const& currentUrl() const {
        return history[currentIndex];
    }
};

struct Reload {};

struct Loaded {
    Res<> result;
};

struct GoBack {};

struct GoForward {};

struct InspectElement {
    Opt<Dom::EventTarget> target;
};

struct UpdateLocation {
    String location;
};

struct NavigateLocation {};

using Action = Union<
    Reload,
    Loaded,
    GoBack,
    GoForward,
    InspectElement,
    InspectAction,
    Navigate,
    UpdateLocation,
    NavigateLocation>;

Async::_Task<Opt<Action>> navigateAsync(Rc<WebView> webview, Navigate nav, Async::CancellationToken ct) {
    co_return Some(Loaded{(co_await webview->loadLocationAsync(nav.url, nav.action, ct))});
}

Ui::Task<Action> reduce(State& s, Action a) {
    return a.visit(
        [&](Reload) -> Ui::Task<Action> {
            if (s.status == Status::LOADING)
                return NONE;
            s.status = Status::LOADING;
            return Some(navigateAsync(s.webview, s.currentUrl(), Async::CancellationToken::uninterruptible()));
        },
        [&](Loaded l) -> Ui::Task<Action> {
            s.status = Status::LOADED;
            s.loadingResult = l.result;
            s.locationInput = s.currentUrl().url.str();
            return NONE;
        },
        [&](GoBack) -> Ui::Task<Action> {
            s.currentIndex--;
            return reduce(s, Reload{});
        },
        [&](GoForward) -> Ui::Task<Action> {
            s.currentIndex++;
            return reduce(s, Reload{});
        },
        [&](InspectElement inspectElement) -> Ui::Task<Action> {
            s.inspect.visible = true;
            if (auto& [target] = inspectElement.target)
                s.inspect.apply(target.visit([](auto const& node) {
                    return InspectSelectNode{node};
                }));
            return NONE;
        },
        [&](InspectAction a) -> Ui::Task<Action> {
            s.inspect.apply(a);

            if (s.inspect.paginated) {
                auto prefs = Style::ViewerPrefs::forRender();
                prefs.colorScheme = s.inspect.colorScheme.unwrapOr(Style::ColorScheme{Keywords::LIGHT});
                s.webview->changeArea(Style::DisplayArea::forPrint(s.inspect.settings));
                s.webview->changePrefs(prefs);
            }

            return NONE;
        },
        [&](Navigate n) -> Ui::Task<Action> {
            s.history.trunc(s.currentIndex + 1);
            s.history.pushBack(n);
            s.currentIndex++;
            return reduce(s, Reload{});
        },
        [&](UpdateLocation u) -> Ui::Task<Action> {
            s.locationInput = u.location;
            return NONE;
        },
        [&](NavigateLocation) -> Ui::Task<Action> {
            return reduce(s, Navigate{Ref::Url::parse(s.locationInput)});
        }
    );

    return NONE;
}

using Model = Ui::Model<State, Action, reduce>;

} // namespace Vaev::Browser

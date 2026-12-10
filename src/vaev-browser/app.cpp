export module Vaev.Browser:app;

import Karm.App;
import Karm.Gc;
import Karm.Gfx;
import Karm.Kira;
import Karm.Math;
import Karm.Ref;
import Karm.Ui;
import Mdi;
import Vaev.Engine;
import Vaev.View;
import :dialogs;
import :inspect;
import :model;

using namespace Karm::Literals;
using namespace Karm::Math::Literals;
using namespace Karm::Ref::Literals;

namespace Vaev::Browser {

#ifdef __ck_host__

Ui::Child openInDefaultBrowser(State const& s) {
    return Kr::contextMenuItem(
        Some(
            [&](auto& n) {
                auto url = s.currentUrl().url;
                if (url.scheme != "http" and url.scheme != "https" and url.scheme != "file") {
                    Ui::showDialog(
                        n,
                        Kr::alertDialog(
                            "Could not open in default browser"s,
                            Io::format("Only http, https, and file urls can be opened in the default browser.")
                        )
                    );
                    return;
                }

                auto res = App::launch({
                    .action = Ref::Uti::PUBLIC_OPEN,
                    .attachments = {App::Attachment{s.currentUrl().url}},
                });

                if (not res)
                    Ui::showDialog(
                        n,
                        Kr::alertDialog(
                            "Could not open in default browser"s,
                            Io::format("Failed to open in default browser\n\n{}", res)
                        )
                    );
            }
        ),
        Some(Mdi::WEB),
        "Open in default browser..."
    );
}

#endif

Ui::Child mainMenu([[maybe_unused]] State const& s) {
    return Kr::contextMenuContent({
        Kr::contextMenuItem(
            Some(Ui::SINK<>),
            Some(Mdi::BOOKMARK_OUTLINE),
            "Add bookmark..."
        ),
        Kr::separator(),
        Kr::contextMenuItem(
            not s.loadingResult
                ? Opt<Ui::Send<>>{NONE}
                : Some([webview = s.webview](auto& n) {
                      Ui::showDialog(
                          n,
                          View::printDialog(webview)
                      );
                  }),
            Some(Mdi::PRINTER), "Print..."
        ),
#ifdef __ck_host__
        openInDefaultBrowser(s),
#endif
        Kr::separator(),
        Kr::contextMenuItem(Some(Model::bind<InspectAction>(InspectToggleVisible{})), Some(Mdi::CODE_TAGS), "Developer Tools"),
        Kr::separator(),
        Kr::contextMenuItem(Some(Ui::SINK<>), Some(Mdi::COG), "Settings"),
    });
}

Ui::Child addressMenu() {
    return Kr::contextMenuContent({
        Kr::contextMenuDock({
            Ui::labelMedium("Your are viewing a secure page") | Ui::insets(8_au),
            Kr::contextMenuIcon(Some(Ui::SINK<>), Mdi::CLOSE),
        }),
    });
}

Ui::Child reloadButton(State const& s) {
    return (
               s.status == Status::LOADING
                   ? Kr::indeterminedProgress()
                   : Ui::icon(Mdi::REFRESH)
           ) |
           Ui::insets(6_au) |
           Ui::center() |
           Ui::minSize({32_au, 32_au}) |
           Ui::button(Some(Model::bind<Reload>()), Ui::ButtonStyle::subtle());
}

Ui::Child addressBar(State const& s) {
    return Ui::hflow(
               Ui::button(
                   Some(
                       [&](auto& n) {
                           Ui::showPopover(n, n.bound().bottomStart(), addressMenu());
                       }
                   ),
                   Ui::ButtonStyle::subtle(), Mdi::TUNE_VARIANT
               ),
               Ui::input(Ui::TextStyles::labelMedium(), s.locationInput, Model::map<UpdateLocation>()) |
                   Ui::vcenter() |
                   Ui::hscroll() |
                   Ui::grow()
           ) |
           Ui::box({
               .padding = {0_au, 0_au, 0_au, 0_au},
               .borderRadii = 4,
               .backgroundFill = Some(Ui::GRAY800),
           }) |
           Ui::keyboardShortcut(App::Key::ENTER, Model::bind<NavigateLocation>()) |
           Ui::focusable() |
           Ui::keyboardShortcut(App::Key::L, App::KeyMod::CTRL);
}

Ui::Child contextMenu(State const& s, Opt<Dom::EventTarget> target) {
    return Kr::contextMenuContent({
        Kr::contextMenuDock({
            Kr::contextMenuIcon(Model::bindIf<GoBack>(s.canGoBack()), Mdi::ARROW_LEFT),
            Kr::contextMenuIcon(Model::bindIf<GoForward>(s.canGoForward()), Mdi::ARROW_RIGHT),
            Kr::contextMenuIcon(Some(Model::bind<Reload>()), Mdi::REFRESH),
        }),
        Kr::separator(),
        Kr::contextMenuItem(
            Some(
                Model::bind<Navigate>(
                    s.currentUrl().url,
                    Ref::Uti::PUBLIC_MODIFY
                )
            ),
            Some(Mdi::CODE_TAGS),
            "View Source..."
        ),
        Kr::contextMenuItem(
            Some(Model::bind<InspectElement>(target)),
            Some(Mdi::BUTTON_CURSOR),
            "Inspect"
        ),
    });
}

Ui::Child inspectorContent(State const& s) {
    if (not s.loadingResult) {
        return Ui::labelMedium(Ui::GRAY500, "No document") |
               Ui::center() |
               Kr::scaffoldContent();
    }

    return inspect(
        s.webview,
        s.inspect,
        [&](auto& n, auto a) {
            Model::bubble(n, a);
        }
    );
}

Ui::Child alert(State const& s, String title, String body) {
    return Kr::emptyContent({
        Kr::emptyTitle(Mdi::GOOGLE_DOWNASAUR, title),
        Kr::emptyBody(body),
        Kr::emptyFooter({
            Ui::button(Model::bindIf<GoBack>(s.canGoBack()), "Go Back"),
            Ui::button(Some(Model::bind<Reload>()), Ui::ButtonStyle::primary(), "Reload"),
        }),
    });
}

Opt<Dom::OriginatingElement> _selectedElement(State const& s) {
    if (s.inspect.selectedNode)
        if (auto it = s.inspect.selectedNode->as<Dom::Element>())
            return Some(Dom::OriginatingElement{Gc::Ref(*const_cast<Dom::Element*>(it.upgrade()._ptr))});
    return NONE;
}

View::DispatchEvent _dispatchEvent(State const& s) {
    return [&](Ui::Node& n, Dom::Event& domEvent) {
        if (auto e = domEvent.as<Dom::MouseEvent>()) {
            if (e->type == Dom::EventType::CONTEXTMENU)
                Kr::showContextMenu(
                    n,
                    n.bound().topStart() + e->screen.cast<Math::Au>(),
                    contextMenu(s, domEvent.target)
                );
        }
    };
}

View::ViewportProps _viewportProps(State const& s) {
    return {
        .scale = s.inspect.settings.scale,
        .prefersColorScheme = s.inspect.colorScheme,
        .wireframe = s.inspect.wireframe,
        .selected = _selectedElement(s),
    };
}

Ui::Child webview(State const& s) {
    if (not s.loadingResult)
        return alert(s, "The page could not be loaded"s, Io::toStr(s.loadingResult));

    return View::viewport(s.webview, _dispatchEvent(s), _viewportProps(s)) |
           Ui::box({
               .backgroundFill = Some(Gfx::WHITE),
           });
}

Ui::Child _pagedView(State const& s) {
    if (not s.loadingResult)
        return alert(s, "The page could not be loaded"s, Io::toStr(s.loadingResult));
    return View::pagedViewport(s.webview, _dispatchEvent(s), _viewportProps(s));
}

Ui::Child _printPaper(State const& s, Gfx::Snapshot page) {
    auto scale = 1.;

    auto isMobile = App::formFactor == App::FormFactor::MOBILE;
    if (isMobile)
        scale = 0.5;

    Math::Vec2f previewSize{
        640 * scale,
        640 * (1. / s.inspect.settings.pageAspectRatio()) * scale,
    };

    return Ui::canvas(
               page
           ) |
           Ui::box({
               .borderWidth = 1,
               .borderFill = Some(Ui::GRAY50.withOpacity(0.1)),
               .backgroundFill = Some(Gfx::WHITE),
           }) |
           Ui::pinSize(previewSize.cast<Math::Au>());
}

Ui::Child _printPreview(State const& s) {
    (void)s;
    unreachable();
    //
    // Ui::Children pages;
    // for (auto snapshot : s.webview->print(s.inspect.settings)) {
    //     pages.pushBack(_printPaper(s, snapshot));
    // }
    // return Ui::vflow(
    //            8_au,
    //            Math::Align::CENTER,
    //            std::move(pages)
    //        ) |
    //        Ui::insets(32_au) |
    //        Ui::vscroll();
}

Ui::Child appDocument(State const& s) {
    if (s.inspect.paginated)
        return _pagedView(s);
    else
        return webview(s);
}

Ui::Child appContent(State const& s) {
    auto wv = appDocument(s) | Kr::scaffoldContent();
    if (not s.inspect.visible)
        return wv;

    return Ui::hflow(
        wv |
            Ui::grow(),
        inspectorContent(s) | Kr::resizable(Kr::ResizeHandlePosition::START, {600_au}, NONE)
    );
}

export Ui::Child app(State state) {
    return Ui::reducer<Model>(
        std::move(state),
        [](State const& s) {
            auto scaffold = Kr::scaffold({
                .icon = Mdi::SURFING,
                .title = "Browser"s,
                .startTools = Some(
                    [&] -> Ui::Children {
                        return {
                            Ui::button(
                                Model::bindIf<GoBack>(s.canGoBack()),
                                Ui::ButtonStyle::subtle(),
                                Mdi::ARROW_LEFT
                            ) | Ui::keyboardShortcut(App::Key::LEFT, App::KeyMod::ALT, Model::bind<GoBack>()) |
                                Ui::keyboardShortcut(App::Key::LEFT, App::KeyMod::ALT),
                            Ui::button(
                                Model::bindIf<GoForward>(s.canGoForward()),
                                Ui::ButtonStyle::subtle(),
                                Mdi::ARROW_RIGHT
                            ) |
                                Ui::keyboardShortcut(App::Key::RIGHT, App::KeyMod::ALT),
                            reloadButton(s),
                        };
                    }
                ),
                .middleTools = Some(
                    [&] -> Ui::Children {
                        return {
                            Ui::empty(36_au),
                            addressBar(s) | Ui::grow(),
                            Ui::empty(36_au),
                        };
                    }
                ),
                .endTools = Some(
                    [&] -> Ui::Children {
                        return {
                            Ui::button(
                                Some(
                                    [&](Ui::Node& n) {
                                        Ui::showPopover(n, n.bound().bottomEnd(), mainMenu(s));
                                    }
                                ),
                                Ui::ButtonStyle::subtle(),
                                Mdi::DOTS_HORIZONTAL
                            ),
                        };
                    }
                ),
                .body = [&] {
                    return appContent(s);
                },
                .size = {1400_au, 900_au},
            });
            return scaffold |
                   Ui::keyboardShortcut(App::Key::R, App::KeyMod::CTRL, Model::bind<Reload>()) |
                   Ui::keyboardShortcut(App::Key::F5, Model::bind<Reload>()) |
                   Ui::keyboardShortcut(App::Key::F12, Model::bind<InspectAction>(InspectToggleVisible{})) |
                   Ui::keyboardShortcut(App::Key::P, App::KeyMod::CTRL, [&](auto& n) {
                       if (not s.loadingResult)
                           return;

                       Ui::showDialog(
                           n,
                           View::printDialog(s.webview)
                       );
                   });
        }
    );
}

} // namespace Vaev::Browser

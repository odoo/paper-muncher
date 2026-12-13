export module Vaev.Browser:inspect;

import Karm.Core;
import Karm.Debug;
import Karm.Diag;
import Karm.Gc;
import Karm.Gfx;
import Karm.Kira;
import Karm.Math;
import Karm.Print;
import Karm.Ui;
import Mdi;
import Vaev.Engine;

using namespace Karm;
using namespace Karm::Literals;
using namespace Karm::Math::Literals;
using namespace Karm::Fmt::Literals;
using namespace Vaev;

namespace Vaev::Browser {

export enum struct InspectTab {
    ELEMENTS,
    MEDIA,
    FLAGS,

    _LEN,
};

export enum struct InspectStyleTab {
    CASCADED,
    COMPUTED,
    FRAGMENTS,

    _LEN,
};

export struct InspectorNode : Union<Gc::Ref<Dom::Node>, Gc::Ref<Dom::PseudoElement>> {
    using Union::Union;

    template <Meta::Derive<Dom::Node> T>
    Gc::Ptr<T> asDomNode() const {
        return visit(
            [](Gc::Ref<Dom::Node> domNode) -> Gc::Ptr<T> {
                return domNode->as<T>();
            },
            [](Gc::Ref<Dom::PseudoElement>) -> Gc::Ptr<T> {
                return nullptr;
            }
        );
    }

    Gc::Ptr<Dom::PseudoElement> asPseudoElement() const {
        return visit(
            [](Gc::Ref<Dom::Node>) -> Gc::Ptr<Dom::PseudoElement> {
                return nullptr;
            },
            [](Gc::Ref<Dom::PseudoElement> pseudo) -> Gc::Ptr<Dom::PseudoElement> {
                return pseudo;
            }
        );
    };

    Opt<InspectorNode> parentNode() const {
        return visit(
            [](Gc::Ref<Dom::Node> domNode) -> Opt<InspectorNode> {
                if (not domNode->parentNode())
                    return NONE;
                return Some(InspectorNode{domNode->parentNode().upgrade()});
            },
            [](Gc::Ref<Dom::PseudoElement> pseudo) -> Opt<InspectorNode> {
                // TODO: Tree of pseudo elements
                if (not pseudo->parent)
                    return NONE;
                return Some(InspectorNode{Gc::Ref<Dom::Node>{pseudo->parent.upgrade()}});
            }
        );
    }

    bool hasChildren() const {
        return visit(
            [](Gc::Ref<Dom::Node> domNode) {
                if (auto el = domNode->as<Dom::Element>(); el and el->_pseudoElements.len())
                    return true;

                return domNode->hasChildren();
            },
            [](Gc::Ref<Dom::PseudoElement> pseudo) {
                return pseudo->hasChildren();
            }
        );
    }

    Opt<Dom::OriginatingElement> originatingElement() const {
        return visit(
            [](Gc::Ref<Dom::Node> domNode) -> Opt<Dom::OriginatingElement> {
                if (auto const el = domNode->as<Dom::Element>()) {
                    return Some(Dom::OriginatingElement{el.upgrade()});
                }

                return NONE;
            },
            [](Gc::Ref<Dom::PseudoElement> pseudo) -> Opt<Dom::OriginatingElement> {
                return Some(Dom::OriginatingElement{pseudo});
            }
        );
    }

    Vec<InspectorNode> children() const {
        Vec<InspectorNode> res;

        visit(
            [&](Gc::Ref<Dom::Node> domNode) {
                if (auto const el = domNode->as<Dom::Element>()) {
                    for (auto pseudo : el->_pseudoElements.iterValue()) {
                        res.pushBack(pseudo);
                    }
                }
                stableSort(res, [](InspectorNode a, InspectorNode b) {
                    return a.asPseudoElement()->type <=> b.asPseudoElement()->type;
                });

                for (auto child = domNode->firstChild(); child; child = child->nextSibling()) {
                    res.pushBack(child.upgrade());
                }
            },
            [&](Gc::Ref<Dom::PseudoElement> pseudo) {
                for (auto child = pseudo->firstChild(); child; child = child->nextSibling()) {
                    res.pushBack(child.upgrade());
                }
            }
        );

        return res;
    }
};

export struct InspectToggleVisible {};

export struct InspectToggleWireframe {};

export struct InspectSelectFragment {
    usize index;
};

export struct InspectExpandNode {
    InspectorNode node;
};

export struct InspectSelectNode {
    InspectorNode node;
};

export struct InspectChangeFilter {
    String filter;
};

export struct InspectChangePaper {
    Print::PaperStock paper;
};

export struct InspectChangeOrientation {
    Print::Orientation orientation;
};

export struct InspectChangeMargin {
    Print::Margins margins;
};

export struct InspectChangeColorScheme {
    Opt<Style::ColorScheme> value;
};

export struct InspectChangeScale {
    f64 scale;
};

export struct InspectTogglePaginated {};

export struct InspectToggleHeaderFooter {};

export struct InspectToggleShowCustomProperties {};

export struct InspectToggleShowAllProperties {};

export struct InspectToggleFlag {
    Debug::FlagType type;
    Str name;
    bool enabled;
};

export using InspectAction = Union<
    InspectToggleVisible,
    InspectToggleWireframe,
    InspectSelectFragment,
    InspectTab,
    InspectStyleTab,
    InspectExpandNode,
    InspectSelectNode,
    InspectChangeFilter,
    InspectChangePaper,
    InspectChangeOrientation,
    InspectChangeMargin,
    InspectChangeColorScheme,
    InspectChangeScale,
    InspectTogglePaginated,
    InspectToggleHeaderFooter,
    InspectToggleShowCustomProperties,
    InspectToggleShowAllProperties,
    InspectToggleFlag>;

export struct InspectState {
    bool visible = false;
    bool wireframe = false;
    InspectTab tab = InspectTab::ELEMENTS;
    InspectStyleTab styleTab = InspectStyleTab::COMPUTED;
    bool showCustomProperties = false;
    bool showAllProperties = false;

    String filter = ""s;
    Set<InspectorNode> expandedNodes = {};
    Opt<InspectorNode> selectedNode = NONE;
    usize selectedFragmentIndex = 0;

    Opt<Style::ColorScheme> colorScheme;
    Print::Settings settings;
    bool paginated = false;

    void apply(InspectAction action) {
        action.visit(
            [&](InspectToggleVisible const&) {
                visible = not visible;
            },
            [&](InspectToggleWireframe const&) {
                wireframe = not wireframe;
            },
            [&](InspectSelectFragment const& a) {
                selectedFragmentIndex = a.index;
            },
            [&](InspectTab const& a) {
                tab = a;
            },
            [&](InspectStyleTab const& a) {
                styleTab = a;
            },
            [&](InspectExpandNode const& a) {
                if (not expandedNodes.remove(a.node))
                    expandedNodes.add(a.node);
            },
            [&](InspectSelectNode const& a) {
                if (a.node.hasChildren())
                    expandedNodes.add(a.node);
                selectedNode = Some(a.node);
                selectedFragmentIndex = 0;

                for (auto current = selectedNode->parentNode(); current; current = current->parentNode()) {
                    expandedNodes.add(*current);
                }
            },
            [&](InspectChangeFilter const& a) {
                filter = a.filter;
            },
            [&](InspectChangePaper const& a) {
                settings.stock = a.paper;
            },
            [&](InspectChangeOrientation const& a) {
                settings.orientation = a.orientation;
            },
            [&](InspectChangeMargin const& a) {
                settings.margins = a.margins;
            },
            [&](InspectChangeScale const& a) {
                settings.scale = a.scale;
            },
            [&](InspectChangeColorScheme const& a) {
                colorScheme = a.value;
            },
            [&](InspectTogglePaginated const&) {
                paginated = not paginated;
            },
            [&](InspectToggleHeaderFooter const&) {
                settings.headerFooter = not settings.headerFooter;
            },
            [&](InspectToggleShowCustomProperties const&) {
                showCustomProperties = not showCustomProperties;
            },
            [&](InspectToggleShowAllProperties const&) {
                showAllProperties = not showAllProperties;
            },
            [&](InspectToggleFlag const& a) {
                (void)Debug::toggleFlag(a.type, a.name, a.enabled);
            }
        );
    }
};

auto guide() {
    return Ui::hflow(
        Ui::empty(8_au),
        Kr::separator(),
        Ui::empty(9_au)
    );
}

auto idented(isize ident) {
    return [ident](Ui::Child c) -> Ui::Child {
        Ui::Children res;
        res.pushBack(Ui::empty(4_au));
        for (isize i = 0; i < ident; i++) {
            res.pushBack(guide());
        }
        res.pushBack(c);
        return Ui::hflow(res);
    };
}

Opt<Str> directInnerText(Dom::Element const& el) {
    if (not el.hasChildren())
        return NONE;
    if (el.countChildren() != 1)
        return NONE;
    if (auto text = el.firstChild()->as<Dom::Text>()) {
        auto data = text->data();
        if (Re::match(Re::zeroOrMore(Re::space()), data) == Match::YES)
            return Some(""s);
        if (data.len() > 64 or contains(data, "\n"s))
            return Some("…");
        return Some(data);
    }
    return NONE;
}

Ui::Child elementStartTag(Dom::Element const& el, bool expanded) {
    auto style = Ui::TextStyles::codeSmall().withColor(Ui::ACCENT500).withMultiline(false);
    auto prose = makeRc<Gfx::Prose>(style, style);
    prose->append("<"s);
    prose->append(Io::toStr(el.qualifiedName));

    prose->pushSpan(prose->currentSpanStyle().withColor(Ui::ACCENT400));

    for (auto const& attr : el.attributes) {
        prose->append(" "s);
        prose->append(Io::toStr(attr.qualifiedName));
        prose->append("=\""s);

        prose->pushSpan(prose->currentSpanStyle().withColor(Gfx::AMBER500));
        prose->append(attr.value);
        prose->popSpan();

        prose->append("\""s);
    }
    prose->popSpan();

    auto text = directInnerText(el);
    if (el.hasChildren() and text != ""s) {
        prose->append(">"s);
        if (not expanded) {
            prose->pushSpan(prose->currentSpanStyle().withColor(Ui::GRAY300));
            prose->append(text.unwrapOr("…"));
            prose->popSpan();

            prose->append("</"s);
            prose->append(Io::toStr(el.qualifiedName));
            prose->append(">"s);
        }
    } else {
        prose->append("/>"s);
    }

    return Ui::text(
        prose
    );
}

Ui::Child elementEndTag(Dom::Element const& el) {
    return Ui::text(
        Ui::TextStyles::codeSmall().withColor(Ui::ACCENT500),
        "</{}>", el.qualifiedName
    );
}

Str displayToBadge(Style::Display d) {
    if (d == Style::Display::GRID)
        return "grid";
    else if (d == Style::Display::FLEX)
        return "flex";
    else if (d == Style::Display::TABLE)
        return "grid";
    else
        return "";
}

Opt<Ui::Child> itemHeader(InspectorNode n, Ui::Action<InspectAction> a, bool expanded) {
    if (n.asDomNode<Dom::Document>()) {
        return Some(Ui::codeMedium("#document"));
    } else if (n.asDomNode<Dom::DocumentType>()) {
        return Some(Ui::codeMedium("#document-type"));
    } else if (auto tx = n.asDomNode<Dom::Text>()) {
        auto data = tx->data();
        if (Re::match(Re::zeroOrMore(Re::space()), data) == Match::YES)
            return NONE;
        return Some(Ui::codeMedium(Ui::GRAY300, "{}", data));
    } else if (auto el = n.asDomNode<Dom::Element>()) {
        if (not n.hasChildren())
            return Some(elementStartTag(*el, false));

        auto displayBagde = displayToBadge(el->computedValues()->display);
        return Some(
            Ui::hflow(
                Ui::icon(
                    expanded ? Mdi::CHEVRON_DOWN : Mdi::CHEVRON_RIGHT
                ) |
                    Ui::button(
                        Some([n, a](auto& btn) {
                            a(btn, InspectExpandNode{n});
                        }),
                        Ui::ButtonStyle::subtle()
                    ),
                elementStartTag(*el, expanded),
                Kr::badge(Ui::GRAY500, displayBagde) | Ui::cond(displayBagde != "")
            )
        );
    } else if (auto comment = n.asDomNode<Dom::Comment>()) {
        return Some(Ui::codeMedium(Gfx::GREEN, "<!-- {} -->", comment->data()));
    } else if (auto pseudo = n.asPseudoElement()) {
        return Some(Ui::codeSmall(Gfx::PINK, "{}", pseudo->type.str()));
    } else {
        unreachable();
    }
}

Ui::Child itemFooter(InspectorNode n, isize ident) {
    if (auto el = n.asDomNode<Dom::Element>())
        return Ui::hflow(el->countChildren() ? guide() : Ui::empty(), elementEndTag(*el)) | idented(ident);
    return Ui::empty();
}

Ui::ButtonStyle selected() {
    return {
        .idleStyle = {
            .backgroundFill = Some(Ui::GRAY800),
            .foregroundFill = Ui::GRAY300,
        },
        .hoverStyle = {
            .borderWidth = 1,
            .backgroundFill = Some(Ui::GRAY600),
        },
        .pressStyle = {
            .borderWidth = 1,
            .backgroundFill = Some(Ui::GRAY700),
        },
    };
}

Opt<Ui::Child> item(InspectorNode n, InspectState const& s, Ui::Action<InspectAction> a, bool expanded, isize ident) {
    auto style = s.selectedNode == n ? selected() : Ui::ButtonStyle::subtle().withRadii(0);
    auto header = itemHeader(n, a, expanded);
    if (not header)
        return NONE;
    return Some(
        Ui::button(
            Some([n, a](auto& btn) {
                a(btn, InspectSelectNode{n});
            }),
            style,
            header.expect() | idented(ident)
        )
    );
}

Opt<Ui::Child> node(InspectorNode n, InspectState const& s, Ui::Action<InspectAction> a, isize ident = 0) {
    bool expanded = n.asDomNode<Dom::Document>() or s.expandedNodes.contains(n);
    auto i = item(n, s, a, expanded, ident);
    if (not i)
        return NONE;

    Ui::Children children{i.expect()};
    if (expanded) {
        for (auto const& child : n.children()) {
            if (auto const& [item] = node(child, s, a, n.asDomNode<Dom::Document>() ? 0 : ident + 1))
                children.pushBack(item);
        }
        children.pushBack(itemFooter(n, ident));
    }
    return Some(Ui::vflow(children));
}

Ui::Child noNodeSelected() {
    return Ui::labelMedium("No element selected") |
           Ui::insets({8_au, 16_au}) |
           Ui::center();
}

Ui::Child inspectProperty() {
    auto style = Ui::TextStyles::codeSmall().withColor(Ui::ACCENT400);
    auto prose = makeRc<Gfx::Prose>(style, style);
    prose->append("margin"s);
    prose->pushSpan(prose->currentSpanStyle().withColor(Ui::GRAY300));
    prose->append(": {}"_f("0 0 0 0"s));
    prose->popSpan();
    return Ui::text(prose);
}

Ui::Child inspectStyleRule() {
    return Ui::vflow(
        Ui::vflow(
            Ui::hflow(Ui::codeSmall(".fs-italic {"s), Ui::grow(NONE), Ui::labelSmall("user agent"s)),
            Ui::vflow(
                inspectProperty(),
                inspectProperty(),
                inspectProperty(),
                inspectProperty()
            ) | Ui::insets({0_au, 0_au, 0_au, 16_au}),
            Ui::codeSmall("}"s)
        ) | Ui::insets(6_au),
        Kr::separator()
    );
}

Ui::Child inspectStyleTabCascaded(InspectState const& s) {
    auto content = noNodeSelected();

    if (s.selectedNode) {
        content = Ui::vflow(
                      inspectStyleRule(),
                      inspectStyleRule(),
                      inspectStyleRule(),
                      inspectStyleRule(),
                      inspectStyleRule(),
                      inspectStyleRule(),
                      inspectStyleRule(),
                      inspectStyleRule(),
                      inspectStyleRule()
                  ) |
                  Ui::vscroll();
    }

    return content |
           Kr::scaffoldContent();
}

Ui::Child inspectStyleTabComputed(Rc<WebView> webview, InspectState const& s, Ui::Action<InspectAction> send) {
    auto content = noNodeSelected();

    if (auto const& [selected] = s.selectedNode) {
        if (auto const& [el] = selected.originatingElement()) {
            Ui::Children children;

            for (auto const& [name, registration] : webview->document()->registeredPropertySet.registrations().iterItems()) {
                if (not s.showCustomProperties and startWith(name.str(), "--"s) != Match::NO)
                    continue;

                if (s.filter and startWith(name.str(), s.filter) == Match::NO)
                    continue;

                auto property = registration->load(*el.computedValues());
                if (property->isExpandableProperty())
                    continue;

                if (not s.showAllProperties and property->isInitial())
                    continue;

                auto style = Ui::TextStyles::codeSmall().withColor(Ui::ACCENT400);

                auto prose = makeRc<Gfx::Prose>(style, style);
                prose->append(name.str());
                prose->pushSpan(prose->currentSpanStyle().withColor(Ui::GRAY300));
                prose->append(": "s);
                auto w = Io::StringWriter{};
                if (not property->serialize(w))
                    w.append("<serialization-error>"s);

                auto lex = Css::Lexer{w.str()};
                auto diags = Diag::Collector::ignore();

                eatWhitespace(lex);
                while (not endedDeclarationValue(lex)) {
                    auto component = Css::consumeComponentValue(lex, diags);
                    auto c = Cursor<Css::Sst>{component};
                    auto maybeColor = parseValue<Css::Color>(c);

                    if (maybeColor) {
                        auto resolved = Style::toUsed(maybeColor.take(), Gfx::BLACK);
                        prose->pushSpan(Ui::TextStyles::codeMedium().withColor(resolved));
                        prose->append("■"s);
                        prose->popSpan();
                    }

                    eatWhitespace(lex);
                }

                prose->append(w.take());
                prose->popSpan();

                children.pushBack(
                    Ui::text(prose) |
                    Ui::insets({0_au, 0_au, 0_au, 8_au})
                );
            }

            content = Ui::vflow(children) | Ui::vhscroll();
        }
    }

    auto filterInput = Kr::input(
        Mdi::FILTER,
        "Filter..."s,
        s.filter,
        [send](auto& n, auto text) {
            send(n, InspectChangeFilter{text});
        }
    );

    return Ui::vflow(
               Ui::hflow(
                   4_au,
                   filterInput | Ui::grow(),
                   Kr::checkbox(
                       s.showAllProperties, [send](auto& n, ...) {
                           send(n, InspectToggleShowAllProperties{});
                       },
                       "All"s
                   ),
                   Kr::checkbox(s.showCustomProperties, [send](auto& n, ...) {
                       send(n, InspectToggleShowCustomProperties{});
                   },
                                "Variables"s)
               ) | Ui::insets(6_au),
               content | Ui::grow()
           ) |
           Kr::scaffoldContent() | Ui::pinSize(128_au);
}

Ui::Child inspectStyleBoxInset(Str name, Gfx::Color color, Layout::InsetsAu insets, Ui::Child inner) {
    return Ui::stack(
               Ui::vflow(
                   0_au,
                   Math::Align::CENTER,
                   Ui::labelSmall("{:.2}", insets.top) | Ui::insets(4_au),
                   Ui::hflow(
                       0_au,
                       Math::Align::CENTER,
                       Ui::labelSmall("{:.2}", insets.start) | Ui::insets(4_au),
                       inner,
                       Ui::labelSmall("{:.2}", insets.end) | Ui::insets(4_au)
                   ),
                   Ui::labelSmall("{:.2}", insets.bottom) | Ui::insets(4_au)
               ),
               Ui::labelSmall(name) | Ui::bound() | Ui::insets(4_au)
           ) |
           Ui::box({
               .borderRadii = 2,
               .backgroundFill = Some(color),
           });
}

Ui::Child inspectStyleBoxModel(Rc<Layout::Fragment> fragment) {
    auto contentBox = fragment->contentBox();
    auto content = Ui::labelSmall("{:.2} × {:.2}"s, contentBox.width, contentBox.height) |
                   Ui::center() |
                   Ui::bound() |
                   Ui::box({
                       .padding = {4_au, 12_au},
                       .borderRadii = 2,
                       .backgroundFill = Some(Gfx::BLUE600),
                   }) |
                   Ui::minSize({100_au, Ui::UNCONSTRAINED});

    if (auto const& [boxFragment] = fragment.is<Layout::BoxFragment>()) {
        auto metrics = boxFragment.metrics;
        content = inspectStyleBoxInset(
            "margin",
            Gfx::YELLOW800, metrics.margin,
            inspectStyleBoxInset(
                "border"s,
                Gfx::YELLOW600, metrics.borders,
                inspectStyleBoxInset(
                    "padding"s,
                    Gfx::GREEN600, metrics.padding,
                    content
                )
            )
        );
    }

    return content |
           Ui::insets(16_au) |
           Ui::center() |
           Ui::bound();
}

Ui::Child inspectStyleFragment(Rc<WebView> webview, InspectState const& s, Ui::Action<InspectAction> send) {
    auto content = noNodeSelected();

    if (s.selectedNode) {
        if (auto const& [element] = s.selectedNode->originatingElement()) {
            auto fragments = webview->ensureRender().stacking->visibleFragmentsOf(element) | Collect<Vec<Rc<Layout::Fragment>>>();
            Ui::Children items =
                iter(fragments) |
                Selecti([&, send](auto f, auto i) {
                    return Ui::labelMedium("{} #{}", f->name(), i) |
                           Ui::insets(4_au) |
                           Ui::button(
                               Some(rbind(send, InspectSelectFragment{i})),
                               i == s.selectedFragmentIndex ? Ui::ButtonStyle::regular() : Ui::ButtonStyle::subtle()
                           );
                }) |
                Collect<Ui::Children>();

            if (fragments) {
                content = Ui::vflow(
                    Ui::vflow(4_au, std::move(items)) | Ui::insets(6_au) | Ui::vscroll() | Ui::grow(),
                    inspectStyleBoxModel(fragments[min(s.selectedFragmentIndex, fragments.len())])
                );
            }
        }
    }

    return Ui::vflow(
               Ui::hflow(
                   Kr::checkbox(
                       s.wireframe,
                       [send](auto& n, ...) {
                           send(n, InspectToggleWireframe{});
                       },
                       "Wireframe"s
                   )
                   // TODO: Waiting for the fragment tree to remember breaking information
                   // Kr::checkbox(
                   //     true,
                   //     Ui::SINK<bool>,
                   //     "Show breaks"s
                   // )
               ),
               content | Ui::grow()
           ) |
           Kr::scaffoldContent() |
           Ui::grow();
}

Ui::Child inspectStyleTabContent(Rc<WebView> webview, InspectState const& s, Ui::Action<InspectAction> send) {
    switch (s.styleTab) {
    case InspectStyleTab::CASCADED:
        return inspectStyleTabCascaded(s);
    case InspectStyleTab::COMPUTED:
        return inspectStyleTabComputed(webview, s, send);
    case InspectStyleTab::FRAGMENTS:
        return inspectStyleFragment(webview, s, send);
    default:
        unreachable();
    }
}

Ui::Child inspectStyleTab(Rc<WebView> webview, InspectState const& s, Ui::Action<InspectAction> send) {
    Ui::Children items;
    items.pushBack(
        Ui::hflow(
            Kr::tabbarContent({
                // TODO: Waiting for the DOM to expose cascaded values
                // Kr::tabbarItem(
                //     s.styleTab == InspectStyleTab::CASCADED,
                //     rbind(send, InspectStyleTab::CASCADED),
                //     Kr::tabarItemLabel(Some(Mdi::FORMAT_LIST_GROUP), "Cascaded"s)
                // ),
                Kr::tabbarItem(
                    s.styleTab == InspectStyleTab::COMPUTED,
                    rbind(send, InspectStyleTab::COMPUTED),
                    Kr::tabarItemLabel(Some(Mdi::VARIABLE), "Computed"s)
                ),
                Kr::tabbarItem(
                    s.styleTab == InspectStyleTab::FRAGMENTS,
                    rbind(send, InspectStyleTab::FRAGMENTS),
                    Kr::tabarItemLabel(Some(Mdi::FORMAT_PAGE_BREAK), "Fragments"s)
                ),
            })
        )
    );

    items.pushBack(
        inspectStyleTabContent(webview, s, send) | Ui::grow()
    );

    return Ui::vflow(
        2_au,
        std::move(items)
    );
}

Ui::Child inspectTabElement(Rc<WebView> webview, InspectState const& s, Ui::Action<InspectAction> send) {
    auto document = webview->document().upgrade();
    return Ui::vflow(
        node(InspectorNode{Gc::Ref<Dom::Node>{document}}, s, send).expect() | Ui::vhscroll() | Kr::scaffoldContent() | Ui::grow(),
        inspectStyleTab(webview, s, send) | Kr::resizable(Kr::ResizeHandlePosition::TOP, {320_au}, NONE)
    );
}

Ui::Child _paperSelect(InspectState const& s, Ui::Action<InspectAction> send) {
    return Kr::select(Kr::selectValue(s.settings.stock.name), [send] -> Ui::Children {
        Vec<Ui::Child> groups;

        bool first = false;
        for (auto& serie : Print::SERIES) {
            Vec<Ui::Child> items;
            items.pushBack(Kr::selectLabel(serie.name));
            for (auto const& stock : serie.stocks) {
                items.pushBack(Kr::selectItem(Some(rbind(send, InspectChangePaper{stock})), stock.name));
            }

            if (not first)
                groups.pushBack(Kr::separator());
            groups.pushBack(Kr::selectGroup(std::move(items)));

            first = false;
        }

        return groups;
    });
}

Ui::Child inspectTabMedia(InspectState const& s, Ui::Action<InspectAction> send) {
    Ui::Children sections;

    sections.pushBack(
        Ui::vflow(
            Kr::tabRow(
                "Color Scheme"s,
                {
                    Kr::tabbarItem(s.colorScheme == NONE, rbind(send, InspectChangeColorScheme{NONE}), Kr::tabarItemLabel(NONE, "Auto"s)),
                    Kr::tabbarItem(s.colorScheme == Keywords::LIGHT, rbind(send, InspectChangeColorScheme{Some(Style::ColorScheme{Keywords::LIGHT})}), Kr::tabarItemLabel(NONE, "Light"s)),
                    Kr::tabbarItem(s.colorScheme == Keywords::DARK, rbind(send, InspectChangeColorScheme{Some(Style::ColorScheme{Keywords::DARK})}), Kr::tabarItemLabel(NONE, "Dark"s)),
                }
            ),
            Kr::numberRow(
                s.settings.scale,
                [send](auto& n, f64 scale) {
                    send(n, InspectChangeScale{scale});
                },
                0.1,
                "Scale"s
            ),
            Kr::tabRow(
                "Flow"s,
                {
                    Kr::tabbarItem(not s.paginated, rbind(send, InspectTogglePaginated{}), Kr::tabarItemLabel(NONE, "Continuous"s)),
                    Kr::tabbarItem(s.paginated, rbind(send, InspectTogglePaginated{}), Kr::tabarItemLabel(NONE, "Paginated"s)),
                }
            )
        ) |
        Kr::scaffoldContent()
    );

    if (s.paginated)
        sections.pushBack(
            Ui::vflow(
                Kr::selectRow(
                    Kr::selectValue(
                        s.settings.orientation == Print::Orientation::PORTRAIT
                            ? "Portrait"s
                            : "Landscape"s
                    ),
                    [send] -> Ui::Children {
                        return {
                            Kr::selectItem(Some(rbind(send, InspectChangeOrientation{Print::Orientation::PORTRAIT})), "Portrait"s),
                            Kr::selectItem(Some(rbind(send, InspectChangeOrientation{Print::Orientation::LANDSCAPE})), "Landscape"s),
                        };
                    },
                    "Orientation"s
                ),
                Kr::rowContent(
                    NONE,
                    "Paper"s,
                    NONE,
                    Some(_paperSelect(s, send))
                ),
                Kr::selectRow(
                    Kr::selectValue(Io::format("{}", Io::cased(s.settings.margins, Io::Case::CAPITAL))),
                    [send] -> Ui::Children {
                        return {
                            Kr::selectItem(Some(rbind(send, InspectChangeMargin{Print::MarginOption::NONE})), "None"s),
                            Kr::selectItem(Some(rbind(send, InspectChangeMargin{Print::MarginOption::MINIMUM})), "Minimum"s),
                            Kr::selectItem(Some(rbind(send, InspectChangeMargin{Print::MarginOption::DEFAULT})), "Default"s),
                            Kr::selectItem(Some(rbind(send, InspectChangeMargin{Math::InsetsAu{}})), "Custom"s),
                        };
                    },
                    "Margins"s
                ),

                Kr::checkboxRow(
                    s.settings.headerFooter,
                    [send](auto& n, ...) {
                        send(n, InspectToggleHeaderFooter{});
                    },
                    "Header and footers"s
                )
            ) |
            Kr::scaffoldContent()
        );

    return Ui::vflow(
               4_au,
               std::move(sections)
           ) |
           Ui::vscroll() |
           Ui::grow();
}

Ui::Child _flagSection(Str title, Debug::FlagType type, Ui::Action<InspectAction> send) {
    Vec<Debug::Flag const*> flags;
    for (auto* f = Debug::flags(); f; f = f->next)
        if (f->type == type)
            flags.pushBack(f);

    sort(flags, [](auto const* a, auto const* b) {
        return a->name <=> b->name;
    });

    Ui::Children rows;
    rows.pushBack(Kr::titleRow(title));
    for (auto const* f : flags) {
        rows.pushBack(
            Kr::rowContent(
                NONE,
                f->name,
                Some(String{f->description}),
                Some(Kr::toggle(f->enabled, [send, type = f->type, name = f->name](auto& n, bool value) {
                    send(n, InspectToggleFlag{type, name, value});
                }))
            )
        );
    }

    if (not flags)
        rows.pushBack(Kr::labelRow("No flags"s));

    return Ui::vflow(std::move(rows)) | Kr::scaffoldContent();
}

Ui::Child inspectTabFlags(Ui::Action<InspectAction> send) {
    return Ui::vflow(
               4_au,
               _flagSection("Features"s, Debug::FlagType::FEATURE, send),
               _flagSection("Debug"s, Debug::FlagType::DEBUG, send)
           ) |
           Ui::vscroll() |
           Ui::grow();
}

Ui::Child inspectTabContent(Rc<WebView> webview, InspectState const& s, Ui::Action<InspectAction> send) {
    switch (s.tab) {
    case InspectTab::ELEMENTS:
        return inspectTabElement(webview, s, send);
    case InspectTab::MEDIA:
        return inspectTabMedia(s, send);
    case InspectTab::FLAGS:
        return inspectTabFlags(send);
    default:
        unreachable();
    }
}

export Ui::Child inspect(Rc<WebView> webview, InspectState const& s, Ui::Action<InspectAction> send) {
    return Ui::vflow(
        4_au,
        Ui::hflow(
            Kr::tabbarContent({
                Kr::tabbarItem(
                    s.tab == InspectTab::ELEMENTS,
                    rbind(send, InspectTab::ELEMENTS),
                    Kr::tabarItemLabel(Some(Mdi::CODE_TAGS), "Elements"s)
                ),
                Kr::tabbarItem(
                    s.tab == InspectTab::MEDIA,
                    rbind(send, InspectTab::MEDIA),
                    Kr::tabarItemLabel(Some(Mdi::DEVICES), "Media"s)
                ),
                Kr::tabbarItem(
                    s.tab == InspectTab::FLAGS,
                    rbind(send, InspectTab::FLAGS),
                    Kr::tabarItemLabel(Some(Mdi::FLAG_OUTLINE), "Flags"s)
                ),
            }),
            Ui::grow(NONE),
            Ui::button(
                Some(rbind(send, InspectToggleVisible{})),
                Ui::ButtonStyle::subtle(),
                Mdi::CLOSE
            )
        ),
        inspectTabContent(webview, s, send) | Ui::grow()
    );
}

} // namespace Vaev::Browser

module;

#include <karm/macros>

export module Vaev.Engine:style.rules;

import Karm.Core;
import Karm.Gc;
import Karm.Logger;
import Karm.Ref;

import :css;
import :style.fonts;
import :style.layers;
import :style.media;
import :style.origin;
import :style.page;
import :style.select;
import :style.supports;
import :style.values.primitives;

using namespace Karm;

namespace Vaev::Style {

static auto debugRule = Debug::Flag::debug("web-style-rule", "Print error message related to css rule parsing");

export struct Rule;

// https://www.w3.org/TR/cssom-1/#the-cssstylerule-interface
export struct StyleRule {
    SelectorList selectors = {};
    Vec<Declaration> declarations;
    Vec<Rule> rules = {};
    Origin origin = Origin::AUTHOR;
    bool isNestedDeclarations = false;

    static StyleRule nestedDeclarations(Rc<SelectorList> const& parent, Vec<Declaration> declarations, Origin origin) {
        return {
            .selectors = *parent,
            .declarations = std::move(declarations),
            .origin = origin,
            .isNestedDeclarations = true,
        };
    }

    Opt<Specificity> match(MatchSubject const& subject) const {
        return Style::match(selectors, subject);
    }

    void repr(Io::Emit& e) const;
};

// https://www.w3.org/TR/cssom-1/#the-cssimportrule-interface
export struct ImportRule {
    Ref::Url url;

    void repr(Io::Emit& e) const {
        e("(import-rule {})", url);
    }
};

// https://www.w3.org/TR/css-conditional-3/#the-cssmediarule-interface
export struct MediaRule {
    MediaQuery media;
    Vec<Rule> rules;

    bool match(Media const& m) const {
        return media.match(m);
    }

    void repr(Io::Emit& e) const;
};

// https://drafts.csswg.org/css-cascade-5/#layer-block
export struct LayerBlockRule {
    Opt<LayerName> name;
    Vec<Rule> rules;

    void repr(Io::Emit& e) const;
};

// https://www.w3.org/TR/css-conditional-3/#the-csssupportsrule-interface
export struct SupportsRule {
    bool _matched = false;
    Vec<Rule> rules;

    bool match() const {
        return _matched;
    }

    void repr(Io::Emit& e) const;
};

// https://drafts.csswg.org/css-cascade-5/#layer-empty
export struct LayerStatementRule {
    Vec<LayerName> names;

    void repr(Io::Emit& e) const {
        e("(layer-statement-rule {})", names);
    }
};

// https://www.w3.org/TR/css-fonts-4/#cssfontfacerule
export struct FontFaceRule {
    Vec<FontDescriptor> descriptors;

    void repr(Io::Emit& e) const {
        e("(font-face-rule {})", descriptors);
    }
};

// https://drafts.csswg.org/css-counter-styles-3/#the-counter-style-rule
struct CounterRule {
    CustomIdent name;
    Vec<CounterDescriptor> descriptors;

    void repr(Io::Emit& e) const {
        e("(counter-rule {})", descriptors);
    }
};

// https://drafts.csswg.org/css-namespaces/#syntax
export struct NamespaceRule {
    Opt<Symbol> prefix;
    Symbol url;

    void repr(Io::Emit& e) const {
        e("(namespace-rule {} {})", prefix, url);
    }
};

// https://drafts.csswg.org/css-page-3/#margin-at-rules
#define FOREACH_PAGE_AREA(ITER)                                                     \
    ITER(TOP_LEFT_CORNER, "top-left-corner", "::-vaev-top-left-corner")             \
    ITER(TOP_LEFT, "top-left", "::-vaev-top-left")                                  \
    ITER(TOP_CENTER, "top-center", "::-vaev-top-center")                            \
    ITER(TOP_RIGHT, "top-right", "::-vaev-top-right")                               \
    ITER(TOP_RIGHT_CORNER, "top-right-corner", "::-vaev-top-right-corner")          \
    ITER(RIGHT_TOP, "right-top", "::-vaev-right-top")                               \
    ITER(RIGHT_MIDDLE, "right-middle", "::-vaev-right-middle")                      \
    ITER(RIGHT_BOTTOM, "right-bottom", "::-vaev-right-bottom")                      \
    ITER(BOTTOM_RIGHT_CORNER, "bottom-right-corner", "::-vaev-bottom-right-corner") \
    ITER(BOTTOM_RIGHT, "bottom-right", "::-vaev-bottom-right")                      \
    ITER(BOTTOM_CENTER, "bottom-center", "::-vaev-bottom-center")                   \
    ITER(BOTTOM_LEFT, "bottom-left", "::-vaev-bottom-left")                         \
    ITER(BOTTOM_LEFT_CORNER, "bottom-left-corner", "::-vaev-bottom-left-corner")    \
    ITER(LEFT_BOTTOM, "left-bottom", "::-vaev-left-bottom")                         \
    ITER(LEFT_MIDDLE, "left-middle", "::-vaev-left-middle")                         \
    ITER(LEFT_TOP, "left-top", "::-vaev-left-top")

export enum struct PageArea {
#define ITER(ID, ...) ID,
    FOREACH_PAGE_AREA(ITER)
#undef ITER
        _LEN,
};

export Symbol pageAreaPseudoElement(PageArea area) {
    switch (area) {
#define ITER(ID, NAME, PSEUDO) \
    case PageArea::ID:         \
        return Symbol::from(PSEUDO);
        FOREACH_PAGE_AREA(ITER)
#undef ITER
    case PageArea::_LEN:
        unreachable();
    }
}

// https://drafts.csswg.org/css-page-3/#typedef-page-selector
struct PageSelector {
    Opt<Symbol> name = NONE;
    Vec<PseudoClassSelector> pseudoPages = {};

    void repr(Io::Emit& e) const {
        // TODO
        e("(page-selector name={} pseudoPages={})", name, pseudoPages);
    }
};

// https://drafts.csswg.org/css-page-3/#typedef-page-selector-list
using PageSelectorList = Vec<PageSelector>;

export struct PageMarginRule {
    PageArea area;
    Vec<Declaration> declarations;
};

// https://drafts.csswg.org/css-page-3/#syntax-page-selector
export struct PageRule {
    PageSelectorList selectors;
    Vec<Declaration> declarations;
    Vec<PageMarginRule> margins;
    Origin origin;

    void repr(Io::Emit& e) const {
        // TODO
        e("(page-rule)");
    }
};

// https://www.w3.org/TR/cssom-1/#the-cssrule-interface
using _Rule = Union<
    StyleRule,
    FontFaceRule,
    CounterRule,
    MediaRule,
    SupportsRule,
    ImportRule,
    NamespaceRule,
    PageRule,
    LayerBlockRule,
    LayerStatementRule>;

export struct Rule : _Rule {
    using _Rule::_Rule;

    void repr(Io::Emit& e) const {
        visit([&](auto const& r) {
            e("{}", r);
        });
    }
};

void StyleRule::repr(Io::Emit& e) const {
    e(isNestedDeclarations ? "(nested-declarations-rule" : "(style-rule");
    e.indent();
    e("\nselectors: {}", selectors);
    if (declarations) {
        e.newline();
        e("declarations: [");
        e.indentNewline();
        for (auto const& decl : declarations) {
            e("({} {} important={})\n", decl.property->registration->name, decl.property, decl.important);
        }
        e.deindent();
        e("]\n");
    }
    if (rules) {
        e.newline();
        e("rules: [");
        e.indentNewline();
        for (auto const& rule : rules) {
            e("{}\n", rule);
        }
        e.deindent();
        e("]\n");
    }
    e.deindent();
    e(")");
}

void LayerBlockRule::repr(Io::Emit& e) const {
    e("(layer-block-rule");
    e.indent();
    e("\nname: {}", name);
    if (rules) {
        e.newline();
        e("rules: [");
        e.indentNewline();
        for (auto const& rule : rules) {
            e("{}\n", rule);
        }
        e.deindent();
        e("]\n");
    }
    e.deindent();
    e(")");
}

void MediaRule::repr(Io::Emit& e) const {
    e("(media-rule");
    e.indent();
    e("\nmedia: {}", media);
    if (rules) {
        e.newline();
        e("rules: [");
        e.indentNewline();
        for (auto const& rule : rules) {
            e("{}\n", rule);
        }
        e.deindent();
        e("]\n");
    }
}

void SupportsRule::repr(Io::Emit& e) const {
    e("(supports-rule");
    e.indent();
    e("\nmatched: {}", _matched);
    if (rules) {
        e.newline();
        e("rules: [");
        e.indentNewline();
        for (auto const& rule : rules) {
            e("{}\n", rule);
        }
        e.deindent();
        e("]\n");
    }
}

struct MatchingRule {
    StyleRule const& rule;
    Specificity specificity;
    usize order;
    Layer layer;
};

// MARK: Parsing ===============================================================

export Rule parseRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns);

static Opt<Rule> _parseNestedRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Rc<SelectorList> const& parent);

struct StyleAndRules {
    Vec<Declaration> declarations;
    Vec<Rule> rules;
};

static void _parseNestedItem(RegisteredPropertySet& registry, Css::Sst const& item, Origin origin, NamespaceScope& ns, Rc<SelectorList> const& parent, StyleAndRules& res) {
    if (item == Css::Sst::RULE) {
        if (auto rule = _parseNestedRule(registry, item, origin, ns, parent))
            res.rules.pushBack(rule.take());
        return;
    }

    auto decl = registry.parseDeclaration(item, RegisteredPropertySet::TOP_LEVEL);
    if (not decl)
        return;

    if (not res.rules) {
        res.declarations.pushBack(decl.take());
        return;
    }

    if (auto nested = last(res.rules).is<StyleRule>(); nested and nested->isNestedDeclarations) {
        nested->declarations.pushBack(decl.take());
        return;
    }

    // https://drafts.csswg.org/css-nesting-1/#mixing
    // Declarations coming after or between rules are implicitly
    // wrapped in nested declarations rules, to preserve their
    // order relative to the other rules.
    res.rules.pushBack(StyleRule::nestedDeclarations(parent, {decl.take()}, origin));
}

static StyleAndRules _parseStyleAndRules(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Opt<Rc<SelectorList>> const& nestingParent, Str context) {
    StyleAndRules res;
    for (auto const& item : sst.content) {
        if (item != Css::Sst::RULE and item != Css::Sst::DECL) {
            logWarnIf(debugRule, "unexpected item in {} rule: {}", context, item.type);
        } else if (auto const& [parent] = nestingParent) {
            _parseNestedItem(registry, item, origin, ns, parent, res);
        } else if (item == Css::Sst::RULE) {
            res.rules.pushBack(parseRule(registry, item, origin, ns));
        } else {
            logWarnIf(debugRule, "unexpected declaration in {} rule", context);
        }
    }
    return res;
}

// https://drafts.csswg.org/css-nesting-1/#nested-group-rules
static Vec<Rule> _parseGroupRuleContents(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Opt<Rc<SelectorList>> const& nestingParent, Str context) {
    auto [declarations, rules] = _parseStyleAndRules(registry, sst, origin, ns, nestingParent, context);
    if (auto const& [parent] = nestingParent)
        if (declarations)
            rules.pushFront(StyleRule::nestedDeclarations(parent, std::move(declarations), origin));
    return std::move(rules);
}

static StyleRule _parseStyleRuleBlock(RegisteredPropertySet& registry, Css::Sst const& sst, SelectorList selectors, Origin origin, NamespaceScope& ns) {
    StyleRule res;
    res.selectors = std::move(selectors);
    res.origin = origin;

    auto [declarations, rules] = _parseStyleAndRules(registry, sst, origin, ns, Some(makeRc<SelectorList>(res.selectors)), "style"s);
    res.declarations = std::move(declarations);
    res.rules = std::move(rules);
    return res;
}

static StyleRule _parseStyleRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    // Parse the selector.
    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;
    SelectorList selectors;
    if (auto s = parseSelector(prefixContent, ns)) {
        selectors = s.take();
    } else {
        logWarnIf(debugRule, "failed to parse selector: {}: {}", prefix->content, s);
    }

    return _parseStyleRuleBlock(registry, sst, std::move(selectors), origin, ns);
}

// https://drafts.csswg.org/css-nesting-1/#syntax
static Opt<StyleRule> _parseNestedStyleRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Rc<SelectorList> const& parent) {
    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;
    auto selectors = parseNestedSelector(prefixContent, parent, ns);

    // An invalid nested style rule is ignored, along with its contents, but does not invalidate its parent rule.
    if (not selectors) {
        logWarnIf(debugRule, "failed to parse nested selector: {}: {}", prefix->content, selectors);
        return NONE;
    }

    return Some(_parseStyleRuleBlock(registry, sst, selectors.take(), origin, ns));
}

// https://www.w3.org/TR/cssom-1/#the-cssimportrule-interface
static ImportRule _parseImportRule(Css::Sst const&) {
    return {};
}

// https://www.w3.org/TR/css-conditional-3/#the-cssmediarule-interface
static MediaRule _parseMediaRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Opt<Rc<SelectorList>> const& nestingParent = NONE) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    MediaRule res;

    // Parse the media query.
    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;
    res.media = parseMediaQuery(prefixContent);

    // Parse the rules.
    res.rules = _parseGroupRuleContents(registry, sst, origin, ns, nestingParent, "media"s);

    return res;
}

// https://www.w3.org/TR/css-conditional-3/#the-csssupportsrule-interface
static SupportsRule _parseSupportsRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Opt<Rc<SelectorList>> const& nestingParent = NONE) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    SupportsRule res;

    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;

    res._matched = parseSupportsCondition(registry, prefixContent);
    res.rules = _parseGroupRuleContents(registry, sst, origin, ns, nestingParent, "supports"s);

    return res;
}

// https://drafts.csswg.org/css-cascade-5/#typedef-layer-name
static Res<LayerName> _parseLayerName(Cursor<Css::Sst>& c) {
    LayerName name;
    while (true) {
        if (c.ended() or *c != Css::Token::IDENT)
            return Error::invalidData("expected layer name");

        // The CSS-wide keywords are reserved for future use, and cause the rule
        // to be invalid at parse time if used as an ident in the <layer-name>.
        Str segment = c->token.data;
        if (eqCi(segment, "initial"s) or
            eqCi(segment, "inherit"s) or
            eqCi(segment, "unset"s) or
            eqCi(segment, "revert"s) or
            eqCi(segment, "revert-layer"s))
            return Error::invalidData("css-wide keyword in layer name");

        name.pushBack(Symbol::from(segment));
        c.next();

        if (c.ended() or *c != Css::Token::DELIM or c->token.data != "."s)
            return Ok(name);
        c.next();
    }
}

// https://drafts.csswg.org/css-cascade-5/#layer-block
static Res<LayerBlockRule> _parseLayerBlockRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Opt<Rc<SelectorList>> const& nestingParent) {
    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    LayerBlockRule res;

    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;
    eatWhitespace(prefixContent);
    if (not prefixContent.ended()) {
        res.name = Some(try$(_parseLayerName(prefixContent)));
        eatWhitespace(prefixContent);
        if (not prefixContent.ended())
            return Error::invalidData("unexpected tokens after layer name");
    }

    res.rules = _parseGroupRuleContents(registry, sst, origin, ns, nestingParent, "layer"s);

    return Ok(std::move(res));
}

// https://drafts.csswg.org/css-cascade-5/#layer-empty
static Res<LayerStatementRule> _parseLayerStatementRule(Css::Sst const& sst) {
    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;

    LayerStatementRule res;
    eatWhitespace(prefixContent);
    while (true) {
        res.names.pushBack(try$(_parseLayerName(prefixContent)));
        eatWhitespace(prefixContent);
        if (prefixContent.ended())
            return Ok(res);
        if (not prefixContent.skip(Css::Token::COMMA))
            return Error::invalidData("expected comma in layer list");
        eatWhitespace(prefixContent);
    }
}

static Rule _parseLayerRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Opt<Rc<SelectorList>> const& nestingParent = NONE) {
    if (sst.flags.has(Css::Sst::WITH_BLOCK)) {
        if (auto rule = _parseLayerBlockRule(registry, sst, origin, ns, nestingParent))
            return rule.take();
    } else {
        if (auto rule = _parseLayerStatementRule(sst))
            return rule.take();
    }

    logWarnIf(debugRule, "invalid '@layer' at-rule: {}", sst);
    return LayerStatementRule{};
}

// https://www.w3.org/TR/css-fonts-4/#cssfontfacerule
static FontFaceRule _parseFontFaceRule(Css::Sst const& sst) {
    return {parseDeclarations<FontDescriptor>(sst)};
}

// https://drafts.csswg.org/css-counter-styles-3/#the-counter-style-rule
static CounterRule _parseCounterRule(Css::Sst const& sst) {
    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;
    eatWhitespace(prefixContent);
    auto name = parseValue<CustomIdent>(prefixContent).expect();
    auto descriptors = parseDeclarations<CounterDescriptor>(sst);

    return {
        .name = name,
        .descriptors = descriptors,
    };
}

// https://drafts.csswg.org/css-namespaces/#syntax
static NamespaceRule _parseNamespaceRule(Css::Sst const& sst, NamespaceScope& ns) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;

    eatWhitespace(prefixContent);
    Opt<Symbol> maybePrefix;
    if (*prefixContent == Css::Token::IDENT) {
        maybePrefix = Some(Symbol::from(prefixContent->token.data));
        prefixContent.next();
    }

    eatWhitespace(prefixContent);
    auto maybeUrl = parseValue<String>(prefixContent);
    if (not maybeUrl) {
        maybeUrl = parseUrlIntoString(prefixContent);
    }
    if (not maybeUrl) {
        logWarn("expected namespace URI, got: {}", prefixContent);
        return {NONE, ""_sym};
    }

    // Store the namespace.
    if (maybePrefix)
        ns.prefixes.put(maybePrefix.expect(), Symbol::from(maybeUrl.expect()));
    else
        ns.default_ = Some(Symbol::from(maybeUrl.expect()));

    return {maybePrefix, Symbol::from(maybeUrl.take())};
}

static Opt<PageArea> _parsePageArea(Css::Token const& tok) {
    Str name = next(tok.data);

#define ITER(ID, NAME, PSEUDO) \
    if (name == NAME)          \
        return Some(PageArea::ID);
    FOREACH_PAGE_AREA(ITER)
#undef ITER

    logWarn("unknown page area: {}", name);

    return NONE;
}

static Res<PageSelector> _parsePageSelector(Cursor<Css::Sst>& s) {
    if (s.ended())
        return Error::invalidData("unexpected end of content");

    PageSelector res;

    if (s.peek() == Css::Token::IDENT) {
        res.name = Some(Symbol::from(s.peek().token.data));
        s.next();
    }

    while (s.skip(Css::Token::COLON)) {
        if (not s.ended() and s.peek() == Css::Token::IDENT) {
            if (s.peek() == Css::Token::ident("left")) {
                res.pseudoPages.pushBack(PseudoClassSelector{PseudoClass::VAEV_LEFT});
                s.next();
                continue;
            } else if (s.peek() == Css::Token::ident("right")) {
                res.pseudoPages.pushBack(PseudoClassSelector{PseudoClass::VAEV_RIGHT});
                s.next();
                continue;
            } else if (s.peek() == Css::Token::ident("first")) {
                res.pseudoPages.pushBack(PseudoClassSelector{PseudoClass::VAEV_FIRST});
                s.next();
                continue;
            } else if (s.peek() == Css::Token::ident("blank")) {
                res.pseudoPages.pushBack(PseudoClassSelector{PseudoClass::VAEV_BLANK});
                s.next();
                continue;
            }
        }

        return Error::invalidData("invalid pseudo-page");
    }

    return Ok(std::move(res));
}

static Res<PageSelectorList> _parsePageSelectorList(Cursor<Css::Sst>& s) {

    PageSelectorList res;

    bool first = true;

    Css::eatWhitespace(s);

    while (not s.ended()) {
        if (not first) {
            if (not s.skip(Css::Token::COMMA))
                return Error::invalidData("expected ',' between page selectors");
            Css::eatWhitespace(s);
        }

        auto pageSelector = try$(_parsePageSelector(s));

        Css::eatWhitespace(s);

        Css::eatWhitespace(s);

        res.pushBack(std::move(pageSelector));

        if (first)
            first = false;
    }

    return Ok(std::move(res));
}

static PageRule _parsePageRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    PageRule res;
    res.origin = origin;

    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;

    if (auto s = _parsePageSelectorList(prefixContent)) {
        res.selectors = s.take();
    } else {
        logWarnIf(debugRule, "failed to parse selector: {}: {}", prefix->content, s);
    }

    NamespaceScope ns = {};

    for (auto const& item : sst.content) {
        if (item == Css::Sst::DECL) {
            if (auto decl = registry.parseDeclaration(item, RegisteredPropertySet::TOP_LEVEL)) {
                res.declarations.pushBack(decl.take());
            }
        } else if (item == Css::Sst::RULE and item.token == Css::Token::AT_KEYWORD) {
            auto area = _parsePageArea(item.token);
            if (not area) {
                logWarnIf(debugRule, "invalid margin area name");
                continue;
            }

            Vec<Declaration> marginDeclarations;
            for (auto const& marginItem : item.content) {
                if (auto decl = registry.parseDeclaration(marginItem, RegisteredPropertySet::TOP_LEVEL)) {
                    marginDeclarations.pushBack(decl.take());
                } else {
                    logWarnIf(debugRule, "unexpected declaration in page margin rule");
                }
            }

            res.margins.pushBack(PageMarginRule{
                .area = *area,
                .declarations = std::move(marginDeclarations),
            });
        } else {
            logWarnIf(debugRule, "unexpected declaration in page rule");
        }
    }

    return res;
}

export Rule parseRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    auto tok = sst.token;
    if (tok.data == "@media")
        return _parseMediaRule(registry, sst, origin, ns);
    else if (tok.data == "@import")
        return _parseImportRule(sst);
    else if (tok.data == "@font-face")
        return _parseFontFaceRule(sst);
    else if (tok.data == "@counter-style")
        return _parseCounterRule(sst);
    else if (tok.data == "@page")
        return _parsePageRule(registry, sst, origin);
    else if (tok.data == "@supports") {
        return _parseSupportsRule(registry, sst, origin, ns);
    } else if (tok.data == "@namespace") {
        return _parseNamespaceRule(sst, ns);
    } else if (tok.data == "@layer") {
        return _parseLayerRule(registry, sst, origin, ns);
    } else
        return _parseStyleRule(registry, sst, origin, ns);
}

// https://drafts.csswg.org/css-nesting-1/#nested-group-rules
static Opt<Rule> _parseNestedRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Rc<SelectorList> const& parent) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    auto tok = sst.token;
    if (tok.data == "@media")
        return Some(Rule{_parseMediaRule(registry, sst, origin, ns, Some(parent))});
    else if (tok.data == "@supports")
        return Some(Rule{_parseSupportsRule(registry, sst, origin, ns, Some(parent))});
    else if (tok.data == "@layer")
        return Some(_parseLayerRule(registry, sst, origin, ns, Some(parent)));
    else if (tok == Css::Token::AT_KEYWORD) {
        logWarnIf(debugRule, "unexpected nested at-rule: {}", tok.data);
        return NONE;
    } else if (auto rule = _parseNestedStyleRule(registry, sst, origin, ns, parent))
        return Some(Rule{rule.take()});
    return NONE;
}

export Res<> serialize(Io::TextWriter& w, Rule const& rule, isize indentation = 0) {
    return rule.visit(
        [&](StyleRule const& r) -> Res<> {
            for (isize i = 0; i < indentation; i++)
                try$(w.writeRune(' '));

            try$(serialize(w, r.selectors));
            try$(w.writeStr(" {\n"s));

            indentation += 4;

            for (auto const& decl : r.declarations) {
                for (isize i = 0; i < indentation; i++)
                    try$(w.writeRune(' '));

                try$(w.writeStr(decl.property->registration->name.str()));
                try$(w.writeStr(": "s));
                try$(decl.property->serialize(w));
                try$(w.writeStr(";\n"s));
            }

            for (auto const& nested : r.rules) {
                try$(serialize(w, nested, indentation));
                try$(w.writeRune('\n'));
            }

            indentation -= 4;

            for (isize i = 0; i < indentation; i++)
                try$(w.writeRune(' '));

            try$(w.writeStr("}"s));

            return Ok();
        },
        [&](MediaRule const& r) -> Res<> {
            for (isize i = 0; i < indentation; i++)
                try$(w.writeRune(' '));

            try$(Io::format(w, "@media {} {{\n", r.media));

            for (auto const& nested : r.rules) {
                try$(serialize(w, nested, indentation + 4));
                try$(w.writeRune('\n'));
            }

            for (isize i = 0; i < indentation; i++)
                try$(w.writeRune(' '));

            try$(w.writeStr("}"s));

            return Ok();
        },
        [&](SupportsRule const& r) -> Res<> {
            for (isize i = 0; i < indentation; i++)
                try$(w.writeRune(' '));

            try$(Io::format(w, "@supports ({}) {{\n", r._matched));

            for (auto const& nested : r.rules) {
                try$(serialize(w, nested, indentation + 4));
                try$(w.writeRune('\n'));
            }

            for (isize i = 0; i < indentation; i++)
                try$(w.writeRune(' '));

            try$(w.writeStr("}"s));

            return Ok();
        },
        [](auto const&) -> Res<> {
            // TODO
            return Ok();
        }
    );
}

export String serialize(Rule const& rule) {
    Io::StringWriter sw;
    serialize(sw, rule).expect("serializing to a string");
    return sw.take();
}

} // namespace Vaev::Style

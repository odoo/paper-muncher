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

    // https://drafts.csswg.org/css-nesting-1/#nested-declarations-rule
    bool isNestedDeclarations = false;

    // https://drafts.csswg.org/css-nesting-1/#nested-declarations-rule
    // It matches the exact same elements and pseudo-elements as its parent style rule, with the same specificity behavior.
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

export struct PageRule {
    Vec<PageSelector> selectors;
    Vec<Declaration> declarations;
    Vec<PageAreaRule> areas;

    bool match(Page const& page) const {
        if (selectors.len() == 0)
            return true;

        for (auto& s : selectors) {
            if (s.match(page))
                return true;
        }

        return false;
    }

    void apply(RegisteredPropertySet& registry, PageComputedValues& c) const {
        ComputationContext cx;
        for (auto const& [prop, _] : declarations) {
            if (prop->isBogusProperty())
                continue;

            if (prop->isExpandableProperty()) {
                for (auto& longhand : prop->expand(registry, *c.style, *c.style)) {
                    longhand->apply(*c.style, *c.style, cx);
                }
                continue;
            }

            prop->apply(*c.style, *c.style, cx);
        }

        for (auto const& area : areas) {
            auto areaPseudoElement = c.area(area.area);
            area.apply(registry, *c.style, *areaPseudoElement->_computedValues.expect("unstyled page area"));
        }
    }

    void repr(Io::Emit& e) const {
        e("(page-rule\nselectors: {}\ndeclarations: {}\nmargins: {})", selectors, declarations, areas);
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

// https://drafts.csswg.org/cssom-1/#the-cssstylerule-interface
// https://drafts.csswg.org/css-syntax-3/#consume-qualified-rule
// If the first item of child rules is a list of declarations, remove it from child rules and assign it to rule's
// declarations.
struct _StyleAndRules {
    Vec<Declaration> declarations;
    Vec<Rule> rules;
};

static void _parseNestedItem(RegisteredPropertySet& registry, Css::Sst const& item, Origin origin, NamespaceScope& ns, Rc<SelectorList> const& parent, _StyleAndRules& res) {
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
    // Declarations coming after or between rules are implicitly wrapped in nested declarations rules, to preserve their
    // order relative to the other rules.
    res.rules.pushBack(StyleRule::nestedDeclarations(parent, {decl.take()}, origin));
}

static _StyleAndRules _parseStyleAndRules(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin, NamespaceScope& ns, Opt<Rc<SelectorList>> const& nestingParent, Str context) {
    _StyleAndRules res;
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
// Properties can be directly used, acting as if they were nested in a nested declarations rule.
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

static PageRule _parsePageRule(RegisteredPropertySet& registry, Css::Sst const& sst) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    PageRule res;

    // Parse the selector
    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;
    res.selectors = PageSelector::parseList(prefixContent);

    // Parse the properties.
    for (auto const& item : sst.content) {
        if (item == Css::Sst::DECL) {
            if (auto decl = registry.parseDeclaration(item, RegisteredPropertySet::TOP_LEVEL))
                res.declarations.pushBack(decl.take());
        } else if (item == Css::Sst::RULE and item.token == Css::Token::AT_KEYWORD) {
            auto rule = PageAreaRule::parse(registry, item);
            if (rule)
                res.areas.pushBack(*rule);
        } else {
            logWarnIf(debugRule, "unexpected item in style rule: {}", item);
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
        return _parsePageRule(registry, sst);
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

} // namespace Vaev::Style

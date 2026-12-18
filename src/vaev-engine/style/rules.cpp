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

static PageRule _parsePageRule(RegisteredPropertySet& registry, Css::Sst const& sst, Origin origin) {
    if (sst != Css::Sst::RULE)
        panic("expected rule");

    if (sst.prefix != Css::Sst::LIST)
        panic("expected list");

    PageRule res;
    res.origin = origin;

    auto& prefix = sst.prefix.expect();
    Cursor<Css::Sst> prefixContent = prefix->content;

    if (auto s = parsePageSelectorList(prefixContent)) {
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
            auto area = parsePageArea(item.token);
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

export Opt<Rule> adaptForPageTree(Rule const& rule, bool insideSizeDependentMedia = false) {
    auto makePageSelector = [](Vec<SubclassSelector> subclasses = {}) {
        return ComplexSelector{
            .rhs = ComplexSelectorUnit{
                .selector = Some(CompoundSelector{
                    .type = Some(TypeSelector{
                        .qualifiedName = QualifiedNameSelector{
                            NonStandard::NAMESPACE,
                            NonStandard::PAGE_TAG.name,
                        },
                    }),
                    .subclasses = std::move(subclasses),
                }),
            },
        };
    };

    return rule.visit(
        [&](PageRule const& pageRule) -> Opt<Rule> {
            StyleRule pageStyleRule;
            pageStyleRule.origin = pageRule.origin;

            if (isEmpty(pageRule.selectors))
                pageStyleRule.selectors.pushBack(makePageSelector());

            for (auto const& pageSelector : pageRule.selectors) {
                Vec<SubclassSelector> subclasses;
                for (auto const& pseudoPage : pageSelector.pseudoPages) {
                    subclasses.pushBack(pseudoPage);
                }

                // TODO: Support for page name
                pageStyleRule.selectors.pushBack(makePageSelector(std::move(subclasses)));
            }

            pageStyleRule.declarations.ensure(pageRule.declarations.len());
            for (auto const& decl : pageRule.declarations) {
                // https://drafts.csswg.org/css-page-3/#page-size-prop
                // If a size property declaration is qualified by a width, height, device-width, device-height, aspect-ratio,
                // device-aspect-ratio or orientation media query [MEDIAQ] (or other conditional on the size of the paper), then
                // the declaration must be ignored. Media queries do not honor size: they assume the paper size that would be
                // chosen if no @page rules were specified.
                if (insideSizeDependentMedia and decl.property->registration->name == Properties::SIZE) {
                    logWarn("ignored 'size' property because @page is inside a size dependent @media");
                } else {
                    pageStyleRule.declarations.pushBack(decl);
                }
            }

            Opt<Rc<SelectorList>> parent = NONE;

            for (auto const& marginRule : pageRule.margins) {
                if (isEmpty(marginRule.declarations))
                    continue;

                if (not parent)
                    parent = Some(makeRc<SelectorList>(pageStyleRule.selectors));

                StyleRule marginStyleRule;

                marginStyleRule.selectors.pushBack(ComplexSelector{
                    .rhs = ComplexSelectorUnit{
                        .selector = Some(CompoundSelector{
                            .subclasses = {
                                NestingSelector{
                                    .parent = parent,
                                },
                            },
                        }),
                        .pseudo = {
                            PseudoCompoundSelector{.pseudoElement = PseudoElementSelector{pageAreaPseudoElement(marginRule.area)}},
                        },
                    },
                });

                marginStyleRule.declarations = marginRule.declarations;

                pageStyleRule.rules.pushBack(std::move(marginStyleRule));
            }

            return Some(std::move(pageStyleRule));
        },
        [&](MediaRule const& mediaRule) -> Opt<Rule> {
            MediaRule res = {
                .media = mediaRule.media,
                .rules = {},
            };

            for (auto const& childRule : mediaRule.rules) {
                // FIXME: Check that the media-query actually depends on size features.
                if (auto adapted = adaptForPageTree(childRule, true))
                    res.rules.pushBack(adapted.take());
            }

            if (isEmpty(res.rules)) {
                return NONE;
            }

            return Some(std::move(res));
        },
        [&](SupportsRule const& supportsRule) -> Opt<Rule> {
            SupportsRule res = {
                ._matched = supportsRule._matched,
                .rules = {},
            };

            for (auto const& childRule : supportsRule.rules) {
                if (auto adapted = adaptForPageTree(childRule, insideSizeDependentMedia))
                    res.rules.pushBack(adapted.take());
            }

            if (isEmpty(res.rules)) {
                return NONE;
            }

            return Some(std::move(res));
        },
        [&](auto const&) -> Opt<Rule> {
            // TODO
            return NONE;
        }
    );
}

} // namespace Vaev::Style

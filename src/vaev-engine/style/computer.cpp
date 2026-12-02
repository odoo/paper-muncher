export module Vaev.Engine:style.computer;

import Karm.Debug;
import Karm.Font;
import Karm.Gc;
import Karm.Gfx;
import Karm.Logger;

import :dom.document;
import :dom.element;
import :style.ancestorFilter;
import :style.cascaded;
import :style.computed;
import :style.counter;
import :style.layers;
import :style.mpc;
import :style.ruleIndex;
import :style.stylesheet;
import :style.values.primitives;

namespace Vaev::Style {

static auto debugCounters = Debug::Flag::debug("web-css-counters", "Log all the registered CSS counters");
static auto debugMpc = Debug::Flag::debug("web-css-mpc", "Log the matched property cache statistics");

RelativeLengthContextData _initialFontMetrics(RegisteredPropertySet const& registry) {
    auto initial = registry.initialComputedValues();
    ComputationContext cx{};
    cx.populateUsingRootComputedValues(*initial);
    cx.populateUsingOwnComputedValues(*initial);
    return cx;
}

export struct Computer {
    Gc::Heap& _heap;
    DisplayArea _area;
    ViewerPrefs _prefs;
    RegisteredPropertySet& _registeredPropertySet;
    StyleSheetList const& _stylesheets;
    Rc<Font::Database> _fontDatabase;
    Media _media = Media::from(_area, _prefs, _initialFontMetrics(_registeredPropertySet));
    RuleIndex _ruleIndex = {};
    CascadeLayers _layers = {};
    AncestorFilter _ancestorFilter = {};
    Viewport _viewport{.small = _area.viewport};
    Opt<Rc<ComputedValues>> _rootComputedValues = NONE;

    MatchedPropertyCache _mpc = {};

    // MARK: Counters ----------------------------------------------------------

    // https://drafts.csswg.org/css-lists/#counter-scope
    Yield<Dom::OriginatingElement> _iterElementInScope(Dom::Element& el) {
        for (Gc::Ptr<Dom::Node> sibling = el; sibling; sibling = sibling->nextSibling()) {
            if (auto element = sibling->as<Dom::Element>()) {
                co_yield element.upgrade();
                for (Gc::Ref<Dom::Node> child : element->iterDepthFirst())
                    if (auto childElement = child->as<Dom::Element>())
                        co_yield Dom::OriginatingElement{childElement.upgrade()};
            }
        }
    }

    // https://drafts.csswg.org/css-lists/#instantiate-counter:~:text=dynamically%20calculate%20the%20initial%20value
    Integer _dynamicallyCalculateCounterInitialValue(CustomIdent counter, Dom::Element& element) {
        // 1. Let num be 0.
        Integer num = 0;

        // 2. Let lastNonZeroIncrementNegated be 0.
        Integer lastNonZeroIncrementNegated = 0;

        // 3. For each element or pseudo-element el that increments or sets the same counter in the same scope:
        for (auto el : _iterElementInScope(element)) {
            auto maybeCounterIncrement =
                iter(el.computedValues()->counters->increment) |
                FindFirst([&](CounterIncrement const& increment) {
                    return increment.name == counter;
                });

            // 1. Let incrementNegated be el’s counter-increment integer value for this counter, multiplied by -1.
            Integer incrementNegated =
                maybeCounterIncrement
                    .unwrapOr({counter, Some(1)})
                    .value.unwrapOr(1) *
                -1;

            // 2. If incrementNegated is not zero, then set lastNonZeroIncrementNegated to incrementNegated.
            if (incrementNegated != 0)
                lastNonZeroIncrementNegated = incrementNegated;

            // 3. If el sets this counter with counter-set, then add that integer value to num and break this loop.
            auto maybeCounterSet =
                iter(el.computedValues()->counters->set) |
                FindFirst([&](CounterIncrement const& set) {
                    return set.name == counter;
                });

            if (maybeCounterSet) {
                num += maybeCounterSet->value.unwrapOr(0);
                break;
            }

            // 4. Add incrementNegated to num.
            num += incrementNegated;
        }

        // 4. Add lastNonZeroIncrementNegated to num.
        num += lastNonZeroIncrementNegated;

        // 5. Return num.
        return num;
    }

    // https://drafts.csswg.org/css-lists/#auto-numbering
    CounterSet _resolveCounter(CounterSet& parent, CounterSet& sibling, Dom::Element& element, ComputedValues const& style) {
        auto const& countersStyle = *style.counters;
        Dom::ElementHandle elementHandle = &element;

        // 1. Existing counters are inherited from previous elements.
        auto counters = CounterSet::inherits(parent, sibling);

        // 2. New counters are instantiated (counter-reset).
        for (auto& counterReset : countersStyle.reset) {
            Integer initial = counterReset.value.unwrapOrElse([&] {
                return counterReset.reversed ? _dynamicallyCalculateCounterInitialValue(counterReset.name, element) : 0;
            });
            counters.instantiateCounter(elementHandle, counterReset, initial);
        }

        // 3. Counter values are incremented (counter-increment).
        if (countersStyle.increment) {
            for (auto& counterIncrement : countersStyle.increment) {
                counters.increment(elementHandle, counterIncrement);
            }
        } else if (style.display == Display::Item::YES) {
            // https://www.w3.org/TR/css-lists-3/#list-item-counter
            counters.increment(elementHandle, {.name = CustomIdent{"list-item"_sym}, .value = Some(1)});
        }

        // 4. Counter values are explicitly set (counter-set).
        for (auto& counterSet : countersStyle.set)
            counters.set(elementHandle, counterSet);

        return counters;
    }

    CounterSet _resolveCounters(CounterSet& parentCounters, CounterSet& siblingCounters, Dom::Element& el) {
        CounterSet currentCounters = _resolveCounter(
            parentCounters,
            siblingCounters,
            el,
            *el.computedValues()
        );
        CounterSet childSiblingCounters = {};

        for (auto child = el.firstChild(); child; child = child->nextSibling()) {
            if (auto childEl = child->as<Dom::Element>()) {
                childSiblingCounters = _resolveCounters(
                    currentCounters,
                    childSiblingCounters,
                    *childEl
                );
                childEl->counters = childSiblingCounters;
            }
        }

        return currentCounters;
    }

    // MARK: Cascading ---------------------------------------------------------

    void _evalRule(Rule const& rule, Page const& page, PageComputedValues& c) {
        rule.visit(
            [&](PageRule const& r) {
                if (r.match(page))
                    r.apply(_registeredPropertySet, c);
            },
            [&](MediaRule const& r) {
                if (r.match(_media))
                    for (auto const& subRule : r.rules)
                        _evalRule(subRule, page, c);
            },
            [&](LayerBlockRule const& r) {
                // FIXME: Page rules are applied in source order, ignoring layer order.
                for (auto const& subRule : r.rules)
                    _evalRule(subRule, page, c);
            },
            [&](SupportsRule const& r) {
                if (r.match())
                    for (auto const& subRule : r.rules)
                        _evalRule(subRule, page, c);
            },
            [&](auto const&) {
                // Ignore other rule types
            }
        );
    }

    // MARK: Computing ---------------------------------------------------------

    Rc<Gfx::Fontface> _lookupFontface(ComputedValues const& style) {
        Font::Query fq{
            .weight = Gfx::FontWeight{static_cast<u16>(Math::roundi(style.font->weight))},
            .stretch = Gfx::FontStretch{static_cast<u16>(Math::roundi(style.font->width.value() * 10.0))},
            .style = style.font->style.val,
        };

        for (auto family : style.font->families) {
            if (auto const& [font] = _fontDatabase->queryClosest(family.name, fq))
                return font;
        }

        if (auto const& [font] = _fontDatabase->queryClosest("system"_sym))
            return font;

        return Gfx::Fontface::fallback();
    }

    void _updateFontface(ComputedValues const& parent, Cow<ComputedValues>& values) {
        // FIXME: Use a font-dirty flag instead.
        if (not parent.font.sameInstance(values->font) and
            (parent.font->families != values->font->families or
             parent.font->weight != values->font->weight or
             parent.font->style != values->font->style or
             parent.font->width != values->font->width)) {
            auto font = _lookupFontface(*values);
            values.cow().fontFace = font;
        } else {
            values.cow().fontFace = parent.fontFace;
        }
    }

    // https://www.w3.org/TR/css-cascade-4/#author-presentational-hint-origin
    void _considerHtmlPresentationalHint(MatchSubject& subject, CascadedValues& cascadedValues) {
        if (subject.pseudoElement)
            return;

        if (subject.element->namespaceUri() != Html::NAMESPACE)
            return;

        // https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-fgcolor
        if (auto const& [fgcolor] = subject.element->getAttribute(Html::FGCOLOR_ATTR)) {
            if (auto property = _registeredPropertySet.parseValue(
                    Properties::COLOR, fgcolor, {}
                ))
                cascadedValues.putStyleAttribute(Declaration{property.take(), false}, Origin::AUTHOR_PRESENTATIONAL_HINT, PRESENTATION_HINT_SPEC);
        }

        // https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-bgcolor
        if (auto const& [bgcolor] = subject.element->getAttribute(Html::BGCOLOR_ATTR)) {
            if (auto property = _registeredPropertySet.parseValue(
                    Properties::BACKGROUND_COLOR, bgcolor, {}
                ))
                cascadedValues.putStyleAttribute(Declaration{property.take(), false}, Origin::AUTHOR_PRESENTATIONAL_HINT, PRESENTATION_HINT_SPEC);
        }

        // https://html.spec.whatwg.org/multipage/images.html#sizes-attributes
        if (auto const& [width] = subject.element->getAttribute(Html::WIDTH_ATTR)) {
            if (auto property = _registeredPropertySet.parseValue(
                    Properties::WIDTH, width, {}
                ))
                cascadedValues.putStyleAttribute(Declaration{property.take(), false}, Origin::AUTHOR_PRESENTATIONAL_HINT, PRESENTATION_HINT_SPEC);
        }

        // https://html.spec.whatwg.org/multipage/images.html#sizes-attributes
        if (auto const& [height] = subject.element->getAttribute(Html::HEIGHT_ATTR)) {
            if (auto property = _registeredPropertySet.parseValue(
                    Properties::HEIGHT, height, {}
                ))
                cascadedValues.putStyleAttribute(Declaration{property.take(), false}, Origin::AUTHOR_PRESENTATIONAL_HINT, PRESENTATION_HINT_SPEC);
        }

        // https://html.spec.whatwg.org/multipage/input.html#the-size-attribute
        if (auto const& [size] = subject.element->getAttribute(Html::SIZE_ATTR)) {
            if (auto property = _registeredPropertySet.parseValue(
                    Properties::WIDTH, Io::format("{}ch", size), {}
                ))
                cascadedValues.putStyleAttribute(Declaration{property.take(), false}, Origin::AUTHOR_PRESENTATIONAL_HINT, PRESENTATION_HINT_SPEC);
        }
    }

    void _considerInlineStyleAttribute(MatchSubject& subject, CascadedValues& cascadedValues) {
        if (subject.pseudoElement)
            return;

        auto styleAttr = subject.element->style();

        auto declarations = _registeredPropertySet.parseDeclarations(
            styleAttr ? *styleAttr : "",
            RegisteredPropertySet::TOP_LEVEL
        );
        for (auto& decl : declarations)
            cascadedValues.putStyleAttribute(decl, Origin::INLINE, INLINE_SPEC);
    }

    static void _considerElementAttributes(Cow<ComputedValues>& values, MatchSubject& subject) {
        if (subject.pseudoElement)
            return;

        // https://html.spec.whatwg.org/multipage/obsolete.html#attr-table-align
        if (auto const& [align] = subject.element->getAttribute(Html::ALIGN_ATTR)) {
            if (align == "left") {
                values.cow().text.cow().align = Keywords::LEFT;
            } else if (align == "right") {
                values.cow().text.cow().align = Keywords::RIGHT;
            } else if (align == "center") {
                values.cow().text.cow().align = Keywords::VAEV_BLOCK_CENTER;
            } else if (align == "justify") {
                values.cow().text.cow().align = Keywords::JUSTIFY;
            }
        }
    }

    // https://svgwg.org/specs/integration/#svg-css-sizing
    void _applySvgElementSizingRules(Gc::Ref<Dom::Element> svgEl, CascadedValues& cascadedValues) {
        if (auto parentEl = svgEl->parentElement()) {
            // **If we have an <svg> element inside a CSS context**
            if (parentEl->qualifiedName.ns == Svg::NAMESPACE)
                return;

            // To resolve 'auto' value on ‘svg’ element if the ‘viewBox’ attribute is not specified:
            // - ...
            // - If any of the sizing attributes are missing, resolve the missing ‘svg’ element width to '300px' and missing
            // height to '150px' (using CSS 2.1 replaced elements size calculation).
            if (svgEl->hasAttribute(Svg::VIEW_BOX_ATTR))
                return;

            if (not svgEl->hasAttribute(Svg::WIDTH_ATTR))
                cascadedValues.putStyleAttribute(
                    Declaration{
                        .property = _registeredPropertySet.parseValue(Properties::WIDTH, "300px", {}).expect(),
                        .important = false,
                    },
                    Origin::AUTHOR_PRESENTATIONAL_HINT,
                    PRESENTATION_HINT_SPEC
                );

            if (not svgEl->hasAttribute(Svg::HEIGHT_ATTR))
                cascadedValues.putStyleAttribute(
                    Declaration{
                        .property = _registeredPropertySet.parseValue(Properties::HEIGHT, "150px", {}).expect(),
                        .important = false,
                    },
                    Origin::AUTHOR_PRESENTATIONAL_HINT,
                    PRESENTATION_HINT_SPEC
                );
        }
    }

    // https://svgwg.org/svg2-draft/styling.html#PresentationAttributes
    void _considerSvgPresentationAttributes(MatchSubject& subject, CascadedValues& cascadedValues) {
        // Presentation attributes contribute to the author level of the cascade, followed by all other author-level
        // style sheets, and have specificity 0.

        if (subject.pseudoElement)
            return;

        if (subject.element->qualifiedName.ns != Svg::NAMESPACE)
            return;

        for (auto const& attr : subject.element->attributes)
            if (auto const& [prop] = _registeredPropertySet.parsePresentationAttribute(attr.qualifiedName.name, attr.value))
                cascadedValues.putStyleAttribute(Declaration{prop, false}, Origin::AUTHOR_PRESENTATIONAL_HINT, PRESENTATION_HINT_SPEC);

        if (subject.element->qualifiedName == Svg::SVG_TAG)
            _applySvgElementSizingRules(subject.element, cascadedValues);
    }

    // https://drafts.csswg.org/css-cascade/#cascade-origin
    Rc<ComputedValues const> computeValues(ComputedValues const& parent, MatchSubject& subject) {
        auto matchingRules = _ruleIndex.match(subject, _ancestorFilter);

        bool cacheEligible = _mpc.eligible(subject);

        CascadedValues cascadedValues;

        Opt<Cow<ComputedValues>> cached = NONE;
        if (cacheEligible)
            cached = _mpc.lookup(parent, matchingRules);

        Cow<ComputedValues> values = cached.unwrapOrElse([&] {
            auto v = _registeredPropertySet.inheritsComputedValues(parent);

            for (auto const& [styleRule, specificity, order, layer] : matchingRules)
                cascadedValues.putStyleRule(styleRule, _layers.rank(layer), specificity, order);

            return Cow{v};
        });

        if (not cached) {
            _considerHtmlPresentationalHint(subject, cascadedValues);
            _considerInlineStyleAttribute(subject, cascadedValues);
            _considerSvgPresentationAttributes(subject, cascadedValues);

            ComputationContext cx;
            cx.populateUsingViewport(_viewport);

            if (subject.isDocumentElement())
                cx.populateUsingRootComputedValues(*values);
            else if (_rootComputedValues)
                cx.populateUsingRootComputedValues(**_rootComputedValues);

            cx.populateUsingParentComputedValues(parent);
            cx.populateUsingOwnComputedValues(parent);

            cascadedValues.apply(Property::ComputationPhase::CUSTOM_PROPERTY, parent, values, cx);
            cascadedValues.expands(parent, values.cow(), _registeredPropertySet);

            cascadedValues.apply(Property::ComputationPhase::PRE_FONT, parent, values, cx);
            cascadedValues.apply(Property::ComputationPhase::FONT, parent, values, cx);

            _updateFontface(parent, values);

            // NOTE: Correct as long as the computation context doesn't need any NORMAL or LATE property.
            if (subject.isDocumentElement()) {
                _rootComputedValues = Some(makeRc<ComputedValues>(*values));
                cx.populateUsingRootComputedValues(*values);
            }
            cx.populateUsingOwnComputedValues(*values);

            cascadedValues.apply(Property::ComputationPhase::NORMAL, parent, values, cx);
            cascadedValues.apply(Property::ComputationPhase::LATE, parent, values, cx);

            if (cacheEligible)
                _mpc.put(parent, matchingRules, values);
        }

        _considerElementAttributes(values, subject);

        // https://www.w3.org/TR/CSS22/visuren.html#dis-pos-flo
        // Otherwise, if 'position' has the value 'absolute' or 'fixed', the box is absolutely positioned, the computed
        // value of 'float' is 'none', and display is set according to the table below.
        // NOSPEC: Their display is not blockified, and running elements are not floated either.
        // Otherwise, if 'float' has a value other than 'none', the box is floated and 'display' is set according to the
        // table below.
        bool positionedOutOfFlow =
            oneOf(values->position, Keywords::ABSOLUTE, Keywords::FIXED) or
            values->position.is<RunningPosition>();
        if (values->float_ != Keywords::NONE) {
            if (positionedOutOfFlow)
                values.cow().float_ = Keywords::NONE;
            else
                values.cow().display = values->display.blockify();
        }

        // NOSPEC: By default Chrome and other browsers render disc/circle/square
        // list markers a bit larger than their font size would otherwise imply.
        if (subject.pseudoElement == Dom::PseudoElement::MARKER and
            values->content.is<Keywords::Normal>()) {
            auto listStyleType = parent.list->type;
            if (listStyleType == CustomIdent{"disc"_sym} or
                listStyleType == CustomIdent{"circle"_sym} or
                listStyleType == CustomIdent{"square"_sym}) {
                values.cow().transform.cow().transform = TransformList{ScaleTransform{1.25, 1.25}};
            }
        }

        return values._inner;
    }

    Rc<PageComputedValues> computeValues(ComputedValues const& parent, Page const& page) {
        auto computed = makeRc<PageComputedValues>(_heap, parent);

        for (auto const& sheet : _stylesheets.items)
            for (auto const& rule : sheet->rules)
                _evalRule(rule, page, *computed);

        for (auto& area : computed->_areas) {
            auto font = _lookupFontface(*area->computedValues());
            area->_computedValues.expect("unstyled page area")->fontFace = font;
        }

        return computed;
    }

    // MARK: Styling -----------------------------------------------------------

    void generatePseudoElement(ComputedValues const& parentComputedValues, MatchSubject& subject) {
        auto computedValues = computeValues(parentComputedValues, subject);

        // https://drafts.csswg.org/css-content/#valdef-content-none
        // On pseudo-elements it inhibits the creation of the pseudo-element as if it had display: none.
        if (computedValues->content == Keywords::NONE)
            return;

        // https://drafts.csswg.org/css-content/#valdef-content-normal
        if (computedValues->content == Keywords::NORMAL and
            (subject.pseudoElement == Dom::PseudoElement::BEFORE or
             subject.pseudoElement == Dom::PseudoElement::AFTER))
            return;

        subject.element->addPseudoElement(_heap.alloc<Dom::PseudoElement>(subject.pseudoElement.expect(), computedValues));
    }

    void styleElement(ComputedValues const& parentComputedValues, MatchSubject& subject) {
        auto computedValues = computeValues(parentComputedValues, subject);
        subject.element->_computedValues = Some(computedValues);

        // FIXME: This is too broad, in some context an pseudo-elements can generate child pseudo element
        if (not subject.pseudoElement) {
            if (computedValues->display == Display::Item::YES) {
                auto markerSubject = subject.withPseudoElement(Dom::PseudoElement::MARKER);
                generatePseudoElement(*computedValues, markerSubject);
            }

            auto afterSubject = subject.withPseudoElement(Dom::PseudoElement::AFTER);
            generatePseudoElement(*computedValues, afterSubject);
            auto beforeSubject = subject.withPseudoElement(Dom::PseudoElement::BEFORE);
            generatePseudoElement(*computedValues, beforeSubject);

            _ancestorFilter.push(subject);
            for (auto child = subject.element->firstChild(); child; child = child->nextSibling()) {
                if (auto childEl = child->as<Dom::Element>()) {
                    auto elementSubject = subject.withElement(*childEl);
                    styleElement(*computedValues, elementSubject);
                }
            }
            _ancestorFilter.pop();
        }
    }

    // MARK: Body Background ---------------------------------------------------

    // https://www.w3.org/TR/css-backgrounds-3/#body-background
    static void _propagateBodyBackgroundToHtml(Dom::Document& doc) {
        // For documents whose root element is an HTML HTML element or an XHTML html element
        auto htmlElement = doc.documentElement();
        if (htmlElement->namespaceUri() != Html::NAMESPACE)
            return;
        auto rootBackground = htmlElement->computedValues()->backgrounds;

        auto bodyElement = doc.body();
        if (bodyElement == nullptr)
            return;
        auto bodyBackground = bodyElement->computedValues()->backgrounds;

        // If the computed value of background-image on the
        // root element is none and its background-color is transparent
        bool imageIsNone = iter(rootBackground->layers) |
                           All([](auto const& l) {
                               return l.image == NONE;
                           });
        if (rootBackground->color == Gfx::ALPHA and imageIsNone) {
            // User agents must instead propagate the computed values of the
            // background properties from that element’s first HTML BODY
            // or XHTML body child element.
            auto newRootValues = makeRc<ComputedValues>(*htmlElement->computedValues());
            newRootValues->backgrounds = bodyBackground;
            htmlElement->_computedValues = Some(newRootValues);

            auto newBodyValues = makeRc<ComputedValues>(*bodyElement->computedValues());
            newBodyValues->backgrounds = {};
            bodyElement->_computedValues = Some(newBodyValues);
        }
    }

    // MARK: Overflow Viewport Propagation -------------------------------------

    // https://www.w3.org/TR/css-overflow-3/#overflow-propagation
    // NOTE: The viewport never scrolls, the propagated values have no effect on it and are only removed from the
    //       element.
    static void _propagateOverflowToViewport(Dom::Document& doc) {
        // UAs must apply the overflow-* values set on the root element to the viewport when the root element’s
        // display value is not none.
        auto propagatedElement = doc.documentElement();
        if (not propagatedElement or propagatedElement->computedValues()->display == Display::NONE)
            return;

        // However, when the root element is an [HTML] html element (including XML syntax for HTML) whose overflow
        // value is visible (in both axes), and that element has as a child a body element whose display value is
        // also not none, user agents must instead apply the overflow-* values of the first such child element to
        // the viewport.
        if (auto rootValues = propagatedElement->computedValues();
            propagatedElement->namespaceUri() == Html::NAMESPACE and
            rootValues->overflows.x == Keywords::VISIBLE and
            rootValues->overflows.y == Keywords::VISIBLE and
            rootValues->overflows.block == Keywords::VISIBLE and
            rootValues->overflows.inline_ == Keywords::VISIBLE) {
            auto bodyElement = doc.body();
            if (bodyElement and bodyElement->computedValues()->display != Display::NONE)
                propagatedElement = bodyElement;
        }

        // The element from which the value is propagated must then have a used overflow value of visible.
        // NOSPEC: The computed value is changed, used values are not stored apart.
        auto newValues = makeRc<ComputedValues>(*propagatedElement->computedValues());
        newValues->overflows = {};
        propagatedElement->_computedValues = Some(newValues);
    }

    static void _collectCounterStyle(Rule const& rule, CounterDescriptorSet& counters) {
        if (auto it = rule.is<CounterRule>()) {
            CounterDescriptors descriptor;
            for (auto const& d : it->descriptors)
                d.apply(descriptor);
            counters.put(it->name, descriptor);
        } else if (auto block = rule.is<LayerBlockRule>()) {
            for (auto const& subRule : block->rules)
                _collectCounterStyle(subRule, counters);
        }
    }

    CounterStyleSet _resolveCounterStyle(StyleSheetList const& stylesheets) {
        CounterDescriptorSet counters;
        for (auto const& sheet : stylesheets.items)
            for (auto const& rule : sheet->rules)
                _collectCounterStyle(rule, counters);
        return resolveExtends(counters);
    }

    void styleDocument(Dom::Document& doc, CounterSet rootParentCounters = {}) {
        _rootComputedValues = NONE;

        doc.counters = _resolveCounterStyle(*doc.styleSheets);
        logDebugIf(debugCounters, "counters: {}", doc.counters);

        if (auto el = doc.documentElement()) {
            auto initialComputedValues = doc.initialComputedValues();
            initialComputedValues->fontFace = _lookupFontface(*initialComputedValues);

            MatchSubject subject{*el, NONE, doc.isHtmlDocument()};
            styleElement(*initialComputedValues, subject);

            // https://drafts.csswg.org/css-display/#root
            // The root element’s display type is always blockified, and its principal
            // box always establishes an independent formatting context.
            auto rootValues = makeRc<ComputedValues>(*el->computedValues());
            rootValues->display = rootValues->display.blockify();
            el->_computedValues = Some(rootValues);

            CounterSet rootSiblingCounters = {};
            _resolveCounters(
                rootParentCounters,
                rootSiblingCounters,
                *el
            );
        }

        _propagateBodyBackgroundToHtml(doc);
        _propagateOverflowToViewport(doc);
        logDebugIf(debugMpc, "{}", _mpc);
    }

    void build() {
        for (auto const& sheet : _stylesheets.items) {
            for (auto const& rule : sheet->rules) {
                _addRuleToLookup(&rule, _layers.root(sheet->origin));
            }
        }
        _layers.finalize();
    }

    void _addRuleToLookup(Cursor<Rule> rule, Layer layer) {
        rule->visit(
            [&](StyleRule const& r) {
                _ruleIndex.add(r, layer);
            },
            [&](MediaRule const& r) {
                if (r.match(_media))
                    for (auto const& subRule : r.rules)
                        _addRuleToLookup(&subRule, layer);
            },
            [&](LayerStatementRule const& r) {
                for (auto const& name : r.names)
                    _layers.declare(layer, name);
            },
            [&](LayerBlockRule const& r) {
                auto subLayer = r.name
                                    ? _layers.declare(layer, r.name.expect())
                                    : _layers.declareAnonymous(layer);
                for (auto const& subRule : r.rules)
                    _addRuleToLookup(&subRule, subLayer);
            },
            [&](SupportsRule const& r) {
                if (r.match())
                    for (auto const& subRule : r.rules)
                        _addRuleToLookup(&subRule, layer);
            },
            [&](auto const&) {
                // Ignore other rule types
            }
        );
    }
};

} // namespace Vaev::Style

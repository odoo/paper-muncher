module;

#include <karm/macros>

export module Vaev.Engine:style.props.base;

import Karm.Core;
import Karm.Debug;
import Karm.Logger;
import :css.parser;
import :style.computed;
import :style.viewport;

using namespace Karm;

namespace Vaev::Style {

static auto debugProperties = Debug::Flag::debug("css-properties", "Print debug information about CSS properties");

namespace Properties {

#define PROPERTY(NAME, VALUE) export Symbol NAME = Symbol::from(VALUE);
#include "defs/properties.inc"
#undef PROPERTY

} // namespace Properties

export struct RegisteredPropertySet;

export struct ComputationContext :
    RelativeLengthContextData,
    FontSizeContextData {

    void populateUsingViewport(Viewport const& vp) {
        viewportSmallWidth = vp.small.width.value();
        viewportSmallHeight = vp.small.height.value();

        viewportLargeWidth = vp.large.width.value();
        viewportLargeHeight = vp.large.height.value();

        viewportDynamicWidth = vp.dynamic.width.value();
        viewportDynamicHeight = vp.dynamic.height.value();
    }

    void populateUsingRootComputedValues(ComputedValues const& values) {
        Gfx::Font font = Gfx::Font{
            values.fontFace,
            values.font->size.value(),
        };
        rootFontSize = font.fontSize();
        rootXHeight = font.xHeight();
        rootCapHeight = font.capHeight();
        rootZeroAdvance = font.zeroAdvance();
        rootLineHeight = font.lineHeight();
    }

    void populateUsingParentComputedValues(ComputedValues const& values) {
        parentFontSize = values.font->size.value();
    }

    void populateUsingOwnComputedValues(ComputedValues const& values) {
        Gfx::Font font = Gfx::Font{
            values.fontFace,
            values.font->size.value(),
        };
        fontSize = font.fontSize();
        xHeight = font.xHeight();
        capHeight = font.capHeight();
        zeroAdvance = font.zeroAdvance();
        lineHeight = font.lineHeight();
    }
};

export enum struct GuaranteedInvalid { GUARANTEED_INVALID };
export using enum GuaranteedInvalid;

// https://drafts.csswg.org/css-cascade/#initial-value
export using InitialValue = Union<GuaranteedInvalid, Str>;

export struct Property;

export using Longhands = SmallVec<Rc<Property>, 12>;

export struct Property : Meta::NoCopy {
    enum struct Options : u16 {
        // https://drafts.csswg.org/css-cascade-5/#inherited-value
        INHERITED = 1 << 0,

        /// The property is expanded into other properties before being applied.
        EXPAND = 1 << 1,

        // https://drafts.csswg.org/css-cascade-5/#shorthand
        SHORTHAND = EXPAND | (1 << 2),

        // https://drafts.csswg.org/css-logical-1
        // Expanded like a shorthand into the physical property it maps to.
        LOGICAL = EXPAND | (1 << 3),

        // https://drafts.csswg.org/css-variables-2/#custom-property
        CUSTOM_PROPERTY = 1 << 4,

        // https://svgwg.org/svg2-draft/styling.html#PresentationAttributes
        PRESENTATION_ATTRIBUTE = 1 << 5,

        /// Indicates that the property represents an invalid or unrecognized, CSS declaration.
        /// Bogus properties are ignored during the cascade and do not affect computed styles.
        BOGUS_REGISTRATION = 1 << 6,

        // The property is not reset by all:
        // https://drafts.csswg.org/css-cascade/#all-shorthand
        ALL_EXCLUDED = 1 << 7,

        /// The property participates in a bulk-inheritance optimization.
        ///
        /// Instead of calling the virtual `inherit()` method for every individual
        /// property, the engine performs a "fast-path" copy of large state blocks
        /// (e.g., Custom Properties) from parent to child.
        BULK_INHERITED = 1 << 8,
    };

    using enum Options;

    enum struct ComputationPhase {
        /// For custom properties only.
        CUSTOM_PROPERTY,

        /// For 'writing-mode' and 'direction', which logical
        /// properties depend on to be expanded.
        WRITING_MODE,

        /// For properties which font-* properties depend on,
        /// they must not accept <length> as their value.
        PRE_FONT,

        /// For properties that are used to decide the font-face.
        /// If they accept <length>, it must be computed using the
        /// parent's font-face.
        FONT,

        /// For properties that can accept <length> as a value.
        /// Should be the default for most cases.
        NORMAL,

        /// For properties with a dependency on a property within the normal pass.
        LATE,
    };

    /// Defines the metadata, lifecycle, and parsing rules for a specific CSS property.
    ///
    /// The `Registration` acts as a singleton-like factory and behavior contract
    /// for all instances of a given property. It handles parsing raw CSS tokens
    /// into a concrete `Property` instance and dictates how the property interacts
    /// with the cascade (inheritance, initial values).
    // https://drafts.css-houdini.org/css-properties-values-api/#custom-property-registration
    struct Registration : NoCopy {
        Opt<Weak<Registration>> _self;
        Symbol name;
        Flags<Options> flags = {};

        Registration(Symbol name, Flags<Options> flags = {})
            : name(name), flags(flags) {}

        Rc<Registration> self() const {
            return _self
                .expect("node not self bound")
                .upgrade()
                .expect();
        }

        virtual ~Registration() = default;

        /// The pass in which the property belongs, non-trivial
        /// overrides of this method should be justified with a comment.
        virtual ComputationPhase computationPhase() const {
            return ComputationPhase::NORMAL;
        }

        // https://drafts.csswg.org/css-cascade-4/#legacy-name-alias
        virtual SmallVec<Symbol, 1> legacyNameAlias() const {
            return {};
        }

        // https://drafts.csswg.org/css-cascade/#initial-value
        virtual InitialValue initialValue() const = 0;

        mutable Opt<Rc<Property>> _memoInitial = NONE;

        virtual Rc<Property> initial() const {
            if (auto const& [memo] = _memoInitial)
                return memo;

            auto content = initialValue().visit(
                [](GuaranteedInvalid) {
                    return Css::Content{Css::Sst::guaranteedInvalid()};
                },
                [](Str text) {
                    Css::Lexer lex{text};
                    auto diags = Diag::Collector::ignore();
                    auto [content, _] = Css::consumeDeclarationValue(lex, diags);
                    return content;
                }
            );

            Cursor<Css::Sst> c = content;
            Css::eatWhitespace(c);
            auto property = parse(c);
            Css::eatWhitespace(c);
            if (not property or not c.ended())
                logFatal("invalid initial value {} for property {:#}", initialValue(), name);

            _memoInitial = Some(property.take());
            return *_memoInitial;
        }

        virtual Rc<Property> load(ComputedValues const& c) const = 0;

        virtual void inherit(ComputedValues const& parent, ComputedValues& child) const {
            // NOTE: This is the slow fallback path for properties that are not
            //       commonly inherited. Any property marked with the INHERITED
            //       flag should override this method with a faster implementation.
            if (flags.has(INHERITED))
                logFatal("property {:#} marked as INHERITED is using the slow fallback path. override inherit()!", name);

            // NOTE: Since we are copying computed values, we don't expect much new computation to happen
            ComputationContext dummy{};
            load(parent)->apply(parent, child, dummy);
        }

        virtual Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const = 0;

        // https://svgwg.org/svg2-draft/styling.html#PresentationAttributes
        virtual Res<Rc<Property>> parsePresentationAttribute(Str style) {
            Css::Lexer lex{style};
            Diag::Collector diags = Diag::Collector::ignore();
            auto [content, _] = Css::consumeDeclarationValue(lex, diags);
            Cursor<Css::Sst> cursor = content;
            return parse(cursor);
        }
    };

    Rc<Registration> registration;

    Property(Rc<Registration> registration)
        : registration(registration) {}

    virtual ~Property() = default;

    virtual Longhands expand(RegisteredPropertySet&, [[maybe_unused]] ComputedValues const& parent, [[maybe_unused]] ComputedValues& child) const {
        if (isBogusProperty())
            logFatal("trying to expand {:#} which is a bogus property", registration->name);

        if (isExpandableProperty())
            logFatal("expandable property {:#} is missing expand() implementation", registration->name);

        logFatal("expand() called on non expandable property {:#}", registration->name);
        return {};
    }

    virtual void apply([[maybe_unused]] ComputedValues const& parent, [[maybe_unused]] ComputedValues& child, [[maybe_unused]] ComputationContext const& cx) const {
        logFatal("longhand property {:#} is missing apply() implementation", registration->name);
    }

    virtual void repr(Io::Emit& e) const = 0;

    virtual Res<> serialize(Io::TextWriter& w) const {
        auto e = Io::Emit{w};
        repr(e);
        return Ok();
    }

    /// Evaluates and returns the computed value of this property without permanently
    /// altering the target element's computed values.
    Rc<Property> computedValue(ComputedValues const& parent, ComputedValues& child) const {
        ComputationContext cx{};
        auto save = registration->load(child);
        apply(parent, child, cx);
        auto result = registration->load(child);
        save->apply(parent, child, cx);
        return result;
    }

    bool isCustomProperty() const {
        return registration->flags.has(CUSTOM_PROPERTY);
    }

    bool isExpandableProperty() const {
        return registration->flags.has(EXPAND);
    }

    bool isShorthandProperty() const {
        return registration->flags.has(SHORTHAND);
    }

    virtual bool isDefaulted() const {
        return false;
    }

    bool isInitial() const {
        return *registration->initial() == *this;
    }

    /// Determines whether this property instance represents a parsing failure or an unrecognized CSS declaration.
    virtual bool isBogusProperty() const {
        return registration->flags.has(BOGUS_REGISTRATION);
    }

    bool operator==(Property const& other) const {
        // HACK: This is a temporary implementation, it should be replaced
        //       with a more robust equality check that compares the actual
        //       values of the properties.
        return Io::toStr(*this) == Io::toStr(other);
    }
};

// MARK: Custom Property -------------------------------------------------------

// https://drafts.csswg.org/css-variables/#defining-variables
// this symbolizes a custom property, it starts with `--` and can be used to store a value that can be reused in the stylesheet
struct CustomProperty : Property {
    struct Registration : Property::Registration {
        Registration(Symbol name)
            : Property::Registration(name, {INHERITED, CUSTOM_PROPERTY, ALL_EXCLUDED, BULK_INHERITED}) {}

        ComputationPhase computationPhase() const override {
            return ComputationPhase::CUSTOM_PROPERTY;
        }

        // https://drafts.csswg.org/css-variables/#guaranteed-invalid
        InitialValue initialValue() const override {
            return GUARANTEED_INVALID;
        }

        void inherit(ComputedValues const& parent, ComputedValues& child) const override {
            if (auto maybeProp = parent.getCustomProp(name))
                child.setCustomProp(name, maybeProp.expect());
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<CustomProperty>(self(), c.getCustomProp(name).unwrapOr({}));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            Css::Content content{c};
            c.next(c.rem());
            return Ok(makeRc<CustomProperty>(self(), std::move(content)));
        }
    };

    Css::Content _value;

    CustomProperty(Rc<Property::Registration> registration, Css::Content value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.setCustomProp(registration->name, _value);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serialize(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("(custom {})", _value);
    }
};

// MARK: Toggle Property -------------------------------------------------------

// https://drafts.csswg.org/css-values-5/#toggle-notation
// The toggle() expression allows descendant elements to cycle over a list of values instead of inheriting the same value.
struct ToggleProperty : Property {
    Vec<Rc<Property>> _value;

    ToggleProperty(Rc<Property::Registration> registration, Vec<Rc<Property>> value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const& parent, ComputedValues& child) const override {
        // If toggle() is used on a shorthand property, it sets each of its
        // longhands to a toggle() value with arguments corresponding to what
        // the longhand would have received had each of the original toggle()
        // arguments been the sole value of the shorthand.
        Map<Symbol, Vec<Rc<Property>>> props;
        for (auto& shorthand : _value)
            for (auto& longhand : shorthand->expand(registry, parent, child))
                props.lookupOrPutDefault(longhand->registration->name).pushBack(longhand);

        return props.mutIterValue() |
               Select([](Vec<Rc<Property>>& v) {
                   return makeRc<ToggleProperty>(v[0]->registration, std::move(v));
               }) |
               Collect<Longhands>();
    }

    void apply(ComputedValues const& parent, ComputedValues& c, ComputationContext const& cx) const override {
        if (isEmpty(_value))
            return;

        auto parentProperty = registration->load(parent);
        usize index = 0;
        for (auto& p : _value) {
            index++;
            if (parentProperty == p->computedValue(parent, c))
                break;
        }
        _value[index % _value.len()]->apply(parent, c, cx);
    }

    // https://drafts.csswg.org/cssom/#serialize-a-comma-separated-list
    Res<> serialize(Io::TextWriter& w) const override {
        try$(w.writeStr("toggle("s));
        bool first = true;
        for (auto const& prop : _value) {
            if (first) {
                first = false;
            } else {
                try$(w.writeStr(", "s));
            }
            try$(prop->serialize(w));
        }
        return w.writeRune(')');
    }

    void repr(Io::Emit& e) const override {
        e("(toggle {})", _value);
    }
};

// MARK: Deferred Property -----------------------------------------------------

/// A property that could not be parsed, it's used to store the value
/// as-is and apply it with the cascade and custom properties
struct DeferredProperty : Property {
    Css::Content _value;

    DeferredProperty(Rc<Property::Registration> registration, Css::Content value)
        : Property(registration), _value(std::move(value)) {}

    // https://www.w3.org/TR/css-variables-1/#substitute-a-var
    static Res<bool> _expandVariable(Cursor<Css::Sst>& c, Map<Symbol, Css::Content> const& env, Css::Content& out, usize depth) {
        if (depth > 32)
            return Error::invalidData("likely dependency cycle in variables");

        if (not(c->type == Css::Sst::FUNC and
                c->prefix == Css::Token::function("var("))) {
            return Ok(false);
        }

        Cursor<Css::Sst> content = c->content;

        eatWhitespace(content);
        if (content.ended())
            return Ok(true);

        if (content.peek() != Css::Token::IDENT)
            return Ok(true);

        Symbol varName = Symbol::from(content->token.data);

        if (Opt<Css::Content const&> ref = env.lookup(varName)) {
            Cursor<Css::Sst> varContent = *ref;

            if (varContent and varContent.peek() != Css::Token::GUARANTEED_INVALID) {
                try$(_expandContent(varContent, env, out, depth));
                return Ok(true);
            }
        }
        content.next();

        eatWhitespace(content);

        if (not content.skip(Css::Token::COMMA))
            return Ok(true);

        try$(_expandContent(content, env, out, depth));
        return Ok(true);
    }

    static Res<bool> _expandFunction(Cursor<Css::Sst>& c, Map<Symbol, Css::Content> const& env, Css::Content& out, usize depth) {
        if (c->type != Css::Sst::FUNC)
            return Ok(false);

        auto& func = out.emplaceBack(Css::Sst::FUNC);
        func.prefix = c->prefix;
        Cursor<Css::Sst> content = c->content;
        try$(_expandContent(content, env, func.content, depth));

        return Ok(true);
    }

    static Res<> _expandContent(Cursor<Css::Sst>& c, Map<Symbol, Css::Content> const& env, Css::Content& out, usize depth) {
        // NOTE: Hint that we will add all the remaining elements
        out.ensure(out.len() + c.rem());

        while (not c.ended()) {
            if (not try$(_expandVariable(c, env, out, depth + 1)) and
                not try$(_expandFunction(c, env, out, depth))) {
                out.pushBack(*c);
            }

            c.next();
        }

        return Ok();
    }

    Res<Rc<Property>> _expandProperty(ComputedValues& child) const {
        Cursor<Css::Sst> cursor = _value;
        Css::Content out;
        try$(_expandContent(cursor, *child.customProps, out, 0));
        cursor = out;

        // Expanding the variable might have introduced some leading whitespace
        // Accordingly, we need to eat them before parsing
        // See: https://www.w3.org/TR/css-syntax-3/#parse-declaration
        eatWhitespace(cursor);

        auto prop = registration->parse(cursor);
        eatWhitespace(cursor);
        if (not cursor.ended())
            prop = Error::invalidData("unexpected token after property value");

        if (not prop and debugProperties)
            logWarn("failed to parse declaration: {}: {}: {}", registration->name, prop, out);

        return prop;
    }

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const& parent, ComputedValues& child) const override {
        if (not isExpandableProperty())
            logFatal("expand called on non expandable property {:#}", registration->name);

        auto prop = _expandProperty(child);
        if (not prop)
            return {};
        return prop.expect()->expand(registry, parent, child);
    }

    void apply(ComputedValues const& parent, ComputedValues& c, ComputationContext const& cx) const override {
        auto prop = _expandProperty(c);
        if (not prop)
            return;
        prop.expect()->apply(parent, c, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serialize(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("(deferred {})", _value);
    }
};

// MARK: Defaulted Property ----------------------------------------------------

enum struct Default {
    INITIAL, //< represents the value defined as the property’s initial value.
    INHERIT, //< represents the property’s computed value on the parent element.
    UNSET,   //< acts as either inherit or initial, depending on whether the property is inherited or not.
    REVERT,  //< rolls back the cascade to the cascaded value of the earlier origin.

    _LEN,
};

struct DefaultedProperty : Property {
    Default _value;

    DefaultedProperty(Rc<Registration> registration, Default value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const& parent, ComputedValues& child) const override {
        if (_value == Default::INITIAL) {
            // The initial CSS-wide keyword represents the value
            // defined as the property’s initial value.
            // https://drafts.csswg.org/css-cascade/#initial
            return registration->initial()->expand(registry, parent, child);
        } else if (_value == Default::INHERIT) {
            // The inherit CSS-wide keyword represents the property’s
            // computed value on the parent element.
            // https://drafts.csswg.org/css-cascade/#inherit
            return registration->load(parent)->expand(registry, parent, child);
        } else if (_value == Default::UNSET) {
            // The unset CSS-wide keyword acts as either inherit or initial,
            // depending on whether the property is inherited or not.
            // https://drafts.csswg.org/css-cascade/#inherit-initial
            if (registration->flags.has(INHERITED))
                return registration->load(parent)->expand(registry, parent, child);

            return registration->initial()->expand(registry, parent, child);
        } else if (_value == Default::REVERT) {
            // TODO: Implement revert()
            return {};
        } else {
            unreachable();
        }
    }

    void apply(ComputedValues const& parent, ComputedValues& c, ComputationContext const& cx) const override {
        if (_value == Default::INITIAL) {
            // The initial CSS-wide keyword represents the value
            // defined as the property’s initial value.
            // https://drafts.csswg.org/css-cascade/#initial
            registration->initial()->apply(parent, c, cx);
        } else if (_value == Default::INHERIT) {
            // The inherit CSS-wide keyword represents the property’s
            // computed value on the parent element.
            // https://drafts.csswg.org/css-cascade/#inherit
            registration->load(parent)->apply(parent, c, cx);
        } else if (_value == Default::UNSET) {
            // The unset CSS-wide keyword acts as either inherit or initial,
            // depending on whether the property is inherited or not.
            // https://drafts.csswg.org/css-cascade/#inherit-initial
            if (registration->flags.has(INHERITED))
                registration->load(parent)->apply(parent, c, cx);
            else
                registration->initial()->apply(parent, c, cx);

        } else if (_value == Default::REVERT) {
            // TODO: Implement revert()
        } else {
            unreachable();
        }
    }

    bool isDefaulted() const override {
        return true;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("(defaulted {})", _value);
    }
};

// MARK: Bogus Property --------------------------------------------------------

// Represent a property that could not be parsed
struct BogusProperty : Property {
    struct Registration : Property::Registration {
        Registration(Symbol const name)
            : Property::Registration(name, BOGUS_REGISTRATION) {}

        InitialValue initialValue() const override {
            unreachable();
        }

        Rc<Property> load(ComputedValues const&) const override {
            unreachable();
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>&) const override {
            unreachable();
        }
    };

    Css::Content _value;
    Error _error;

    BogusProperty(Rc<Property::Registration> registration, Css::Content value, Error error)
        : Property(registration),
          _value(std::move(value)),
          _error(error) {}

    bool isBogusProperty() const override {
        return true;
    }

    void repr(Io::Emit& e) const override {
        e("{} (error:{})", _value, _error);
    }
};

// // MARK: Declaration --------------------------------------------------------

// https://www.w3.org/TR/cssom-1/#css-declarations
export struct Declaration {
    Rc<Property> property;
    bool important;

    void repr(Io::Emit& e) const {
        e("(decl prop={} important={})", property, important);
    }
};

// MARK: Property Registry -----------------------------------------------------

export struct RegisteredPropertySet {
    Map<Symbol, Symbol> _legacyNameAlias;
    Map<Symbol, Rc<Property::Registration>> _registrations;
    Map<Symbol, Rc<Property::Registration>> _presentationAttributes;

    Vec<Rc<Property::Registration>> _individuallyInherited;

    enum struct Options : u8 {
        GENERATE_BOGUS = 1 << 0,
        GENERATE_CUSTOM_PROPERTY = 1 << 1,
        DEFER_SUBSTITUTION = 1 << 2,
        ALLOW_DEFAULTING = 1 << 3,
        ALLOW_TOGGLE = 1 << 4,

        TOP_LEVEL = GENERATE_BOGUS | GENERATE_CUSTOM_PROPERTY | DEFER_SUBSTITUTION | ALLOW_DEFAULTING | ALLOW_TOGGLE,
    };

    using enum Options;

    auto const& registrations() const {
        return _registrations;
    }

    void registerProperty(
        Symbol const& propertyName,
        Rc<Property::Registration> registration
    ) {
        // Registrations are append-only and property names must be unique.
        expect$(not _registrations.lookup(propertyName));

        auto registrationFlags = registration->flags;

        if (registrationFlags.has(Property::PRESENTATION_ATTRIBUTE))
            _presentationAttributes.put(propertyName, registration);

        for (auto legacyNameAlias : registration->legacyNameAlias())
            _legacyNameAlias.put(legacyNameAlias, registration->name);

        if (registrationFlags.has(Property::INHERITED) and
            not registrationFlags.has(Property::BULK_INHERITED))
            _individuallyInherited.pushBack(registration);

        _registrations.put(propertyName, registration);
    }

    template <typename Property>
    void registerProperty() {
        auto registration = makeRc<typename Property::Registration>();
        registration->_self = Some(registration);
        registerProperty(registration->name, registration);
    }

    Rc<Property::Registration> registerCustomProperty(Symbol const& propertyName) {
        auto registration = makeRc<CustomProperty::Registration>(propertyName);
        registration->_self = Some(registration);
        registerProperty(propertyName, registration);
        return registration;
    }

    Opt<Rc<Property::Registration>> resolveRegistration(Symbol const& unresolvedPropertyName, Flags<Options> options) {
        auto const& propertyName =
            _legacyNameAlias
                .lookup(unresolvedPropertyName)
                .unwrapOr(unresolvedPropertyName);

        if (auto maybeRegistration = _registrations.lookup(propertyName))
            return Some(maybeRegistration.take());

        if (options.has(GENERATE_CUSTOM_PROPERTY)) {
            if (startWith(propertyName.str(), "--"s) == Match::PARTIAL)
                return Some(registerCustomProperty(propertyName));
        }

        if (options.has(GENERATE_BOGUS)) {
            logErrorIf(debugProperties, "unknown property {:#}, generating bogus registration", propertyName);
            return Some(makeRc<BogusProperty::Registration>(propertyName));
        }

        return NONE;
    }

    Opt<Rc<Property::Registration>> resolveRegistration(Str propertyName, Flags<Options> options) {
        return resolveRegistration(Symbol::from(propertyName), options);
    }

    // MARK: Initial -----------------------------------------------------------

    // https://www.w3.org/TR/css-cascade-4/#initial-values
    mutable Opt<Rc<ComputedValues>> _memoInitialComputedValues = NONE;

    Rc<ComputedValues> initialComputedValues() const {
        ComputationContext cx{};
        if (not _memoInitialComputedValues) {
            auto initial = makeRc<ComputedValues>();
            for (auto& [_, registration] : registrations().iterItems())
                if (not registration->flags.has(Property::EXPAND))
                    registration->initial()->apply(*initial, *initial, cx);
            _memoInitialComputedValues = Some(initial);
        }
        return makeRc<ComputedValues>(**_memoInitialComputedValues);
    }

    // MARK: Inherit -----------------------------------------------------------

    // https://www.w3.org/TR/css-cascade-4/#inheriting
    void inheritsComputedValues(ComputedValues const& parent, ComputedValues& child) const {
        // Apply defaulted inheritance fast path for property that supports it.
        child.customProps = parent.customProps;
        child.font = parent.font;
        child.list = parent.list;
        child.text = parent.text;
        child.svgPaint = parent.svgPaint;
        child.table = parent.table;

        // Handle the rest of the properties
        for (auto& registration : _individuallyInherited)
            registration->inherit(parent, child);
    }

    Rc<ComputedValues> inheritsComputedValues(ComputedValues const& parent) const {
        auto computedValues = initialComputedValues();
        inheritsComputedValues(parent, *computedValues);
        return computedValues;
    }

    // MARK: Value Parsing -----------------------------------------------------

    Res<Rc<Property>> _parseDefaulted(Rc<Property::Registration> registration, Cursor<Css::Sst>& content) {
        Default value;
        if (content.skip(Css::Token::ident("initial"))) {
            value = Default::INITIAL;
        } else if (content.skip(Css::Token::ident("inherit"))) {
            value = Default::INHERIT;
        } else if (content.skip(Css::Token::ident("unset"))) {
            value = Default::UNSET;
        } else if (content.skip(Css::Token::ident("revert"))) {
            value = Default::REVERT;
        } else {
            return Error::invalidData("unknown declaration");
        }

        return Ok(makeRc<DefaultedProperty>(registration, value));
    }

    Res<Rc<Property>> _parseToggle(Rc<Property::Registration> registration, Cursor<Css::Sst>& content) {
        if (content.ended())
            return Error::invalidData("unexpected end of input");

        if (content.peek().prefix != Css::Token::function("toggle("))
            return Error::invalidData("unknown declaration");

        Vec<Rc<Property>> options;
        Cursor<Css::Sst> toggleContent = content->content;
        while (not toggleContent.ended()) {
            options.pushBack(try$(registration->parse(toggleContent)));
            skipOmmitableComma(toggleContent);
        }
        content.next();
        return Ok(makeRc<ToggleProperty>(registration, std::move(options)));
    }

    Rc<Property> _deferProperty(Rc<Property::Registration> registration, Slice<Css::Sst> content) {
        return makeRc<DeferredProperty>(registration, content);
    }

    Res<Rc<Property>> parseValue(Symbol const& propertyName, Cursor<Css::Sst> content, Flags<Options> options) {
        Cursor cursor = content;

        auto registration = try$(resolveRegistration(propertyName, options));
        if (registration->flags.has(Property::BOGUS_REGISTRATION))
            return Ok(makeRc<BogusProperty>(registration, content, Error::invalidData("unknow property")));

        eatWhitespace(cursor);
        if (options.has(ALLOW_DEFAULTING)) {
            if (auto defaulted = _parseDefaulted(registration, cursor)) {
                eatWhitespace(cursor);
                if (not cursor.ended())
                    return Error::invalidData("unexpected token after defaulting keyword");

                return defaulted;
            }
        }

        if (options.has(DEFER_SUBSTITUTION) and
            not registration->flags.has(Property::CUSTOM_PROPERTY) and
            Css::containsValidVar(content))
            return Ok(_deferProperty(registration, content));

        if (options.has(ALLOW_TOGGLE)) {
            if (auto toggle = _parseToggle(registration, cursor)) {
                eatWhitespace(cursor);
                if (not cursor.ended())
                    return Error::invalidData("unexpected token after toggle");
                return toggle;
            }
        }

        auto maybeProp = registration->parse(cursor);
        eatWhitespace(cursor);
        if (not cursor.ended())
            maybeProp = Error::invalidData("unexpected token after property value");

        if (options.has(GENERATE_BOGUS) and not maybeProp) {
            auto registration = makeRc<BogusProperty::Registration>(propertyName);
            return Ok(makeRc<BogusProperty>(registration, content, Error::invalidData("un-consumed token in property value")));
        }

        return maybeProp;
    }

    Res<Rc<Property>> parseValue(Symbol const& propertyName, Str propertyValue, Flags<Options> options) {
        Css::Lexer lex{propertyValue};
        Diag::Collector diags = Diag::Collector::ignore();
        auto [content, _] = Css::consumeDeclarationValue(lex, diags);
        return parseValue(propertyName, content, options);
    }

    // MARK: Declaration Parsing -----------------------------------------------

    Res<Declaration> parseDeclaration(Css::Sst const& sst, Flags<Options> options) {
        if (sst != Css::Sst::DECL)
            panic("expected declaration");

        if (sst.token != Css::Token::IDENT)
            panic("expected ident");

        auto propertyName = Symbol::from(sst.token.data);
        Cursor<Css::Sst> content = sst.content;
        auto prop = try$(parseValue(propertyName, content, options));
        auto important = sst.flags.has(Css::Sst::IMPORTANT);
        return Ok(Declaration{prop, important});
    }

    Vec<Declaration> parseDeclarations(Css::Content const& sst, Flags<Options> options) {
        Vec<Declaration> res;

        for (auto const& item : sst) {
            if (item != Css::Sst::DECL)
                continue;

            auto prop = parseDeclaration(item, options);
            if (not prop)
                continue;
            res.pushBack(prop.take());
        }

        return res;
    }

    Vec<Declaration> parseDeclarations(Css::Sst const& sst, Flags<Options> options) {
        return parseDeclarations(sst.content, options);
    }

    Vec<Declaration> parseDeclarations(Str style, Flags<Options> options) {
        Css::Lexer lex{style};
        auto diags = Diag::Collector::ignore();
        auto sst = Css::consumeDeclarationList(lex, diags, true);
        return parseDeclarations(sst, options);
    }

    Opt<Rc<Property>> parsePresentationAttribute(Symbol attrName, Str value) const {
        Symbol lower = Symbol::from(toLower(attrName.str()));
        auto registration = try$(_presentationAttributes.lookup(lower));
        return registration->parsePresentationAttribute(value).ok();
    }
};

} // namespace Vaev::Style

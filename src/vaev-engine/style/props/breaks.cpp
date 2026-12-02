module;

#include <karm/macros>

export module Vaev.Engine:style.props.breaks;

import Karm.Core;
import :style.props.base;
import :css.parser;
import :style.computed;
import :style.values.keywords;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// MARK: Breaks ----------------------------------------------------------------

// https://www.w3.org/TR/css-break-3/#propdef-break-after
export struct BreakAfterProperty : Property {
    using Value = Css::BreakBetween;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BREAK_AFTER) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BreakAfterProperty>(self(), c.break_->after);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BreakAfterProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BreakAfterProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.break_.cow().after = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-break-3/#propdef-break-before
export struct BreakBeforeProperty : Property {
    using Value = Css::BreakBetween;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BREAK_BEFORE) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BreakBeforeProperty>(self(), c.break_->before);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BreakBeforeProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BreakBeforeProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.break_.cow().before = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-break-3/#break-within
export struct BreakInsideProperty : Property {
    using Value = Css::BreakInside;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BREAK_INSIDE) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BreakInsideProperty>(self(), c.break_->inside);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BreakInsideProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BreakInsideProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.break_.cow().inside = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// MARK: Page Break Aliases --------------------------------------------------

// https://www.w3.org/TR/css-break-3/#page-break-properties
static Res<Css::BreakBetween> _parseLegacyPageBreak(Cursor<Css::Sst>& c) {
    if (c.skip(Css::Token::ident("auto")))
        return Ok(Keywords::AUTO);
    if (c.skip(Css::Token::ident("always")))
        return Ok(Keywords::PAGE);
    if (c.skip(Css::Token::ident("avoid")))
        return Ok(Keywords::AVOID);
    if (c.skip(Css::Token::ident("left")))
        return Ok(Keywords::LEFT);
    if (c.skip(Css::Token::ident("right")))
        return Ok(Keywords::RIGHT);
    return Error::invalidData("expected auto, always, avoid, left or right");
}

static void _reprLegacyPageBreak(Io::Emit& e, Css::BreakBetween value) {
    if (value == Keywords::PAGE)
        e("always");
    else
        e("{}", value);
}

// https://www.w3.org/TR/css-break-3/#page-break-properties
export struct PageBreakAfterProperty : Property {
    using Value = Css::BreakBetween;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PAGE_BREAK_AFTER, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PageBreakAfterProperty>(self(), c.break_->after);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PageBreakAfterProperty>(self(), try$(_parseLegacyPageBreak(c))));
        }
    };

    Value _value;

    PageBreakAfterProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BreakAfterProperty>(registry.resolveRegistration(Properties::BREAK_AFTER, {}).expect(), _value),
        };
    }

    void repr(Io::Emit& e) const override {
        _reprLegacyPageBreak(e, _value);
    }
};

// https://www.w3.org/TR/css-break-3/#page-break-properties
export struct PageBreakBeforeProperty : Property {
    using Value = Css::BreakBetween;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PAGE_BREAK_BEFORE, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PageBreakBeforeProperty>(self(), c.break_->before);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PageBreakBeforeProperty>(self(), try$(_parseLegacyPageBreak(c))));
        }
    };

    Value _value;

    PageBreakBeforeProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BreakBeforeProperty>(registry.resolveRegistration(Properties::BREAK_BEFORE, {}).expect(), _value),
        };
    }

    void repr(Io::Emit& e) const override {
        _reprLegacyPageBreak(e, _value);
    }
};

// https://www.w3.org/TR/css-break-3/#page-break-properties
export struct PageBreakInsideProperty : Property {
    using Value = Css::BreakInside;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PAGE_BREAK_INSIDE, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PageBreakInsideProperty>(self(), c.break_->inside);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            if (c.skip(Css::Token::ident("auto")))
                return Ok(makeRc<PageBreakInsideProperty>(self(), Keywords::AUTO));
            if (c.skip(Css::Token::ident("avoid")))
                return Ok(makeRc<PageBreakInsideProperty>(self(), Keywords::AVOID));
            return Error::invalidData("expected auto or avoid");
        }
    };

    Value _value;

    PageBreakInsideProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BreakInsideProperty>(registry.resolveRegistration(Properties::BREAK_INSIDE, {}).expect(), _value),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

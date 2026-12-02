module;

#include <karm/macros>

export module Vaev.Engine:style.props.border;

import Karm.Core;
import :css.parser;
import :style.computed;
import :style.props.base;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// MARK: Borders ---------------------------------------------------------------

// https://drafts.csswg.org/css-backgrounds/#propdef-border-top-color
export struct BorderTopColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_TOP_COLOR) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderTopColorProperty>(self(), specifyValue<Value>(c.borders->top.color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderTopColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderTopColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().top.color = computeValue(_value, c.color);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-border-right-color
export struct BorderRightColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_RIGHT_COLOR) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderRightColorProperty>(self(), specifyValue<Value>(c.borders->end.color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderRightColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderRightColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().end.color = computeValue(_value, c.color);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-border-bottom-color
export struct BorderBottomColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BOTTOM_COLOR) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBottomColorProperty>(self(), specifyValue<Value>(c.borders->bottom.color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBottomColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBottomColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().bottom.color = computeValue(_value, c.color);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-border-left-color
export struct BorderLeftColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_LEFT_COLOR) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderLeftColorProperty>(self(), specifyValue<Value>(c.borders->start.color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderLeftColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderLeftColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().start.color = computeValue(_value, c.color);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

export struct BorderColorProperty : Property {
    using Value = Math::Insets<Css::Color>;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_COLOR, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderColorProperty>(
                self(),
                Math::Insets{
                    specifyValue<Css::Color>(c.borders->top.color),
                    specifyValue<Css::Color>(c.borders->end.color),
                    specifyValue<Css::Color>(c.borders->bottom.color),
                    specifyValue<Css::Color>(c.borders->start.color),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderTopColorProperty>(registry.resolveRegistration(Properties::BORDER_TOP_COLOR, {}).expect(), _value.top),
            makeRc<BorderRightColorProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_COLOR, {}).expect(), _value.end),
            makeRc<BorderBottomColorProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_COLOR, {}).expect(), _value.bottom),
            makeRc<BorderLeftColorProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_COLOR, {}).expect(), _value.start),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-border-left-style
export struct BorderLeftStyleProperty : Property {
    using Value = Gfx::BorderStyle;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_LEFT_STYLE) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderLeftStyleProperty>(self(), c.borders->start.style);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderLeftStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderLeftStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().start.style = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-border-top-style
export struct BorderTopStyleProperty : Property {
    using Value = Gfx::BorderStyle;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_TOP_STYLE) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderTopStyleProperty>(self(), c.borders->top.style);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderTopStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderTopStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().top.style = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-border-right-style
export struct BorderRightStyleProperty : Property {
    using Value = Gfx::BorderStyle;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_RIGHT_STYLE) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderRightStyleProperty>(self(), c.borders->end.style);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderRightStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderRightStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().end.style = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-border-bottom-style
export struct BorderBottomStyleProperty : Property {
    using Value = Gfx::BorderStyle;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BOTTOM_STYLE) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBottomStyleProperty>(self(), c.borders->bottom.style);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBottomStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBottomStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().bottom.style = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-border-style
export struct BorderStyleProperty : Property {
    using Value = Math::Insets<Gfx::BorderStyle>;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_STYLE, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderStyleProperty>(
                self(),
                Math::Insets{
                    c.borders->start.style,
                    c.borders->end.style,
                    c.borders->top.style,
                    c.borders->bottom.style,
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderTopStyleProperty>(registry.resolveRegistration(Properties::BORDER_TOP_STYLE, {}).expect(), _value.top),
            makeRc<BorderRightStyleProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_STYLE, {}).expect(), _value.end),
            makeRc<BorderBottomStyleProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_STYLE, {}).expect(), _value.bottom),
            makeRc<BorderLeftStyleProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_STYLE, {}).expect(), _value.start),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

export struct BorderTopWidthProperty : Property {
    using Value = Css::LineWidth;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_TOP_WIDTH) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderTopWidthProperty>(self(), specifyValue<Value>(c.borders->top.width));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderTopWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderTopWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().top.width = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-width
export struct BorderRightWidthProperty : Property {
    using Value = Css::LineWidth;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_RIGHT_WIDTH) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderRightWidthProperty>(self(), specifyValue<Value>(c.borders->end.width));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderRightWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderRightWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().end.width = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-width
export struct BorderBottomWidthProperty : Property {
    using Value = Css::LineWidth;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BOTTOM_WIDTH) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBottomWidthProperty>(self(), specifyValue<Value>(c.borders->bottom.width));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBottomWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBottomWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().bottom.width = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-width
export struct BorderLeftWidthProperty : Property {
    using Value = Css::LineWidth;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_LEFT_WIDTH) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderLeftWidthProperty>(self(), specifyValue<Value>(c.borders->start.width));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderLeftWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderLeftWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().start.width = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#the-border-radius
export struct BorderTopRightRadiusProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_TOP_RIGHT_RADIUS) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderTopRightRadiusProperty>(
                self(),
                Value{
                    specifyValue<Css::LengthPercentage>(c.borders->radii.c),
                    specifyValue<Css::LengthPercentage>(c.borders->radii.d),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderTopRightRadiusProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderTopRightRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().radii.c = computeValue(_value.v0, cx);
        c.borders.cow().radii.d = computeValue(_value.v1, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#the-border-radius
export struct BorderTopLeftRadiusProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_TOP_LEFT_RADIUS) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderTopLeftRadiusProperty>(
                self(),
                Value{
                    specifyValue<Css::LengthPercentage>(c.borders->radii.b),
                    specifyValue<Css::LengthPercentage>(c.borders->radii.a),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderTopLeftRadiusProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderTopLeftRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().radii.a = computeValue(_value.v1, cx);
        c.borders.cow().radii.b = computeValue(_value.v0, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#the-border-radius
export struct BorderBottomRightRadiusProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BOTTOM_RIGHT_RADIUS) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBottomRightRadiusProperty>(
                self(),
                Value{
                    specifyValue<Css::LengthPercentage>(c.borders->radii.f),
                    specifyValue<Css::LengthPercentage>(c.borders->radii.e),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBottomRightRadiusProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBottomRightRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().radii.e = computeValue(_value.v1, cx);
        c.borders.cow().radii.f = computeValue(_value.v0, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#the-border-radius
export struct BorderBottomLeftRadiusProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BOTTOM_LEFT_RADIUS) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBottomLeftRadiusProperty>(
                self(),
                Value{
                    specifyValue<Css::LengthPercentage>(c.borders->radii.g),
                    specifyValue<Css::LengthPercentage>(c.borders->radii.h),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBottomLeftRadiusProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBottomLeftRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().radii.g = computeValue(_value.v0, cx);
        c.borders.cow().radii.h = computeValue(_value.v1, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#the-border-radius
export struct BorderRadiusProperty : Property {
    using Value = Math::Radii<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_RADIUS, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderRadiusProperty>(self(), specifyValue<Value>(c.borders->radii));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            auto radii = try$(parseValue<Math::Radii<Css::LengthPercentage>>(c));
            return Ok(makeRc<BorderRadiusProperty>(self(), radii));
        }
    };

    Value _value;

    BorderRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.borders.cow().radii = computeValue(_value, cx);
    }

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderTopLeftRadiusProperty>(registry.resolveRegistration(Properties::BORDER_TOP_LEFT_RADIUS, {}).expect(), Pair{_value.b, _value.a}),
            makeRc<BorderTopRightRadiusProperty>(registry.resolveRegistration(Properties::BORDER_TOP_RIGHT_RADIUS, {}).expect(), Pair{_value.c, _value.d}),
            makeRc<BorderBottomRightRadiusProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_RIGHT_RADIUS, {}).expect(), Pair{_value.f, _value.e}),
            makeRc<BorderBottomLeftRadiusProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_LEFT_RADIUS, {}).expect(), Pair{_value.g, _value.h}),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-shorthands
export struct BorderTopProperty : Property {
    using Value = Css::Border;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_TOP, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderTopProperty>(self(), specifyValue<Value>(c.borders->top));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderTopProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderTopProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderTopWidthProperty>(registry.resolveRegistration(Properties::BORDER_TOP_WIDTH, {}).expect(), _value.width),
            makeRc<BorderTopStyleProperty>(registry.resolveRegistration(Properties::BORDER_TOP_STYLE, {}).expect(), _value.style),
            makeRc<BorderTopColorProperty>(registry.resolveRegistration(Properties::BORDER_TOP_COLOR, {}).expect(), _value.color),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-shorthands
export struct BorderRightProperty : Property {
    using Value = BorderTopProperty::Value;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_RIGHT, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderRightProperty>(self(), specifyValue<Value>(c.borders->end));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderRightProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderRightProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderRightWidthProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_WIDTH, {}).expect(), _value.width),
            makeRc<BorderRightStyleProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_STYLE, {}).expect(), _value.style),
            makeRc<BorderRightColorProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_COLOR, {}).expect(), _value.color),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-shorthands
export struct BorderBottomProperty : Property {
    using Value = BorderTopProperty::Value;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_BOTTOM, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBottomProperty>(self(), specifyValue<Value>(c.borders->bottom));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBottomProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBottomProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderBottomWidthProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_WIDTH, {}).expect(), _value.width),
            makeRc<BorderBottomStyleProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_STYLE, {}).expect(), _value.style),
            makeRc<BorderBottomColorProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_COLOR, {}).expect(), _value.color),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-shorthands
export struct BorderLeftProperty : Property {
    using Value = BorderTopProperty::Value;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_LEFT, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderLeftProperty>(self(), specifyValue<Value>(c.borders->start));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderLeftProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderLeftProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderLeftWidthProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_WIDTH, {}).expect(), _value.width),
            makeRc<BorderLeftStyleProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_STYLE, {}).expect(), _value.style),
            makeRc<BorderLeftColorProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_COLOR, {}).expect(), _value.color),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-shorthands
export struct BorderProperty : Property {
    using Value = BorderTopProperty::Value;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderProperty>(self(), specifyValue<Value>(c.borders->top));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderTopWidthProperty>(registry.resolveRegistration(Properties::BORDER_TOP_WIDTH, {}).expect(), _value.width),
            makeRc<BorderTopStyleProperty>(registry.resolveRegistration(Properties::BORDER_TOP_STYLE, {}).expect(), _value.style),
            makeRc<BorderTopColorProperty>(registry.resolveRegistration(Properties::BORDER_TOP_COLOR, {}).expect(), _value.color),

            makeRc<BorderRightWidthProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_WIDTH, {}).expect(), _value.width),
            makeRc<BorderRightStyleProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_STYLE, {}).expect(), _value.style),
            makeRc<BorderRightColorProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_COLOR, {}).expect(), _value.color),

            makeRc<BorderBottomWidthProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_WIDTH, {}).expect(), _value.width),
            makeRc<BorderBottomStyleProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_STYLE, {}).expect(), _value.style),
            makeRc<BorderBottomColorProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_COLOR, {}).expect(), _value.color),

            makeRc<BorderLeftWidthProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_WIDTH, {}).expect(), _value.width),
            makeRc<BorderLeftStyleProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_STYLE, {}).expect(), _value.style),
            makeRc<BorderLeftColorProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_COLOR, {}).expect(), _value.color),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-backgrounds-3/#border-width
export struct BorderWidthProperty : Property {
    using Value = Math::Insets<Css::LineWidth>;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_WIDTH, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderWidthProperty>(
                self(),
                Math::Insets<Css::LineWidth>{
                    specifyValue<Css::LineWidth>(c.borders->top.width),
                    specifyValue<Css::LineWidth>(c.borders->end.width),
                    specifyValue<Css::LineWidth>(c.borders->bottom.width),
                    specifyValue<Css::LineWidth>(c.borders->start.width),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BorderTopWidthProperty>(registry.resolveRegistration(Properties::BORDER_TOP_WIDTH, {}).expect(), _value.top),
            makeRc<BorderRightWidthProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_WIDTH, {}).expect(), _value.end),
            makeRc<BorderBottomWidthProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_WIDTH, {}).expect(), _value.bottom),
            makeRc<BorderLeftWidthProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_WIDTH, {}).expect(), _value.start),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// MARK: Borders - Logical -----------------------------------------------------

static Border const& _physicalBorder(ComputedValues const& c, PhysicalSide side) {
    switch (side) {
    case PhysicalSide::TOP:
        return c.borders->top;
    case PhysicalSide::RIGHT:
        return c.borders->end;
    case PhysicalSide::BOTTOM:
        return c.borders->bottom;
    case PhysicalSide::LEFT:
        return c.borders->start;
    }
    unreachable();
}

static Border const& _logicalBorder(ComputedValues const& c, LogicalSide side) {
    return _physicalBorder(c, toPhysicalSide(side, c.writingMode, c.direction));
}

static Rc<Property> _physicalBorderColor(RegisteredPropertySet& registry, PhysicalSide side, Css::Color value) {
    switch (side) {
    case PhysicalSide::TOP:
        return makeRc<BorderTopColorProperty>(registry.resolveRegistration(Properties::BORDER_TOP_COLOR, {}).expect(), std::move(value));
    case PhysicalSide::RIGHT:
        return makeRc<BorderRightColorProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_COLOR, {}).expect(), std::move(value));
    case PhysicalSide::BOTTOM:
        return makeRc<BorderBottomColorProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_COLOR, {}).expect(), std::move(value));
    case PhysicalSide::LEFT:
        return makeRc<BorderLeftColorProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_COLOR, {}).expect(), std::move(value));
    }
    unreachable();
}

static Rc<Property> _physicalBorderStyle(RegisteredPropertySet& registry, PhysicalSide side, Gfx::BorderStyle value) {
    switch (side) {
    case PhysicalSide::TOP:
        return makeRc<BorderTopStyleProperty>(registry.resolveRegistration(Properties::BORDER_TOP_STYLE, {}).expect(), value);
    case PhysicalSide::RIGHT:
        return makeRc<BorderRightStyleProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_STYLE, {}).expect(), value);
    case PhysicalSide::BOTTOM:
        return makeRc<BorderBottomStyleProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_STYLE, {}).expect(), value);
    case PhysicalSide::LEFT:
        return makeRc<BorderLeftStyleProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_STYLE, {}).expect(), value);
    }
    unreachable();
}

static Rc<Property> _physicalBorderWidth(RegisteredPropertySet& registry, PhysicalSide side, Css::LineWidth value) {
    switch (side) {
    case PhysicalSide::TOP:
        return makeRc<BorderTopWidthProperty>(registry.resolveRegistration(Properties::BORDER_TOP_WIDTH, {}).expect(), std::move(value));
    case PhysicalSide::RIGHT:
        return makeRc<BorderRightWidthProperty>(registry.resolveRegistration(Properties::BORDER_RIGHT_WIDTH, {}).expect(), std::move(value));
    case PhysicalSide::BOTTOM:
        return makeRc<BorderBottomWidthProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_WIDTH, {}).expect(), std::move(value));
    case PhysicalSide::LEFT:
        return makeRc<BorderLeftWidthProperty>(registry.resolveRegistration(Properties::BORDER_LEFT_WIDTH, {}).expect(), std::move(value));
    }
    unreachable();
}

static void _physicalBorderSide(Longhands& longhands, RegisteredPropertySet& registry, PhysicalSide side, Css::Border const& value) {
    longhands.pushBack(_physicalBorderWidth(registry, side, value.width));
    longhands.pushBack(_physicalBorderStyle(registry, side, value.style));
    longhands.pushBack(_physicalBorderColor(registry, side, value.color));
}

// https://drafts.csswg.org/css-logical/#propdef-border-block-start-color
export struct BorderBlockStartColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_START_COLOR, LOGICAL) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockStartColorProperty>(self(), specifyValue<Css::Color>(_logicalBorder(c, LogicalSide::BLOCK_START).color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockStartColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockStartColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderColor(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-end-color
export struct BorderBlockEndColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_END_COLOR, LOGICAL) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockEndColorProperty>(self(), specifyValue<Css::Color>(_logicalBorder(c, LogicalSide::BLOCK_END).color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockEndColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockEndColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderColor(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-color
export struct BorderBlockColorProperty : Property {
    using Value = Pair<Css::Color>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_COLOR, LOGICAL) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockColorProperty>(
                self(),
                Value{
                    specifyValue<Css::Color>(_logicalBorder(c, LogicalSide::BLOCK_START).color),
                    specifyValue<Css::Color>(_logicalBorder(c, LogicalSide::BLOCK_END).color),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderColor(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value.v0),
            _physicalBorderColor(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-start-style
export struct BorderBlockStartStyleProperty : Property {
    using Value = Gfx::BorderStyle;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_START_STYLE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockStartStyleProperty>(self(), _logicalBorder(c, LogicalSide::BLOCK_START).style);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockStartStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockStartStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderStyle(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-end-style
export struct BorderBlockEndStyleProperty : Property {
    using Value = Gfx::BorderStyle;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_END_STYLE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockEndStyleProperty>(self(), _logicalBorder(c, LogicalSide::BLOCK_END).style);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockEndStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockEndStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderStyle(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-style
export struct BorderBlockStyleProperty : Property {
    using Value = Pair<Gfx::BorderStyle>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_STYLE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockStyleProperty>(
                self(),
                Value{
                    _logicalBorder(c, LogicalSide::BLOCK_START).style,
                    _logicalBorder(c, LogicalSide::BLOCK_END).style,
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderStyle(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value.v0),
            _physicalBorderStyle(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-start-width
export struct BorderBlockStartWidthProperty : Property {
    using Value = Css::LineWidth;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_START_WIDTH, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockStartWidthProperty>(self(), specifyValue<Css::LineWidth>(_logicalBorder(c, LogicalSide::BLOCK_START).width));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockStartWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockStartWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderWidth(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-end-width
export struct BorderBlockEndWidthProperty : Property {
    using Value = Css::LineWidth;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_END_WIDTH, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockEndWidthProperty>(self(), specifyValue<Css::LineWidth>(_logicalBorder(c, LogicalSide::BLOCK_END).width));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockEndWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockEndWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderWidth(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-width
export struct BorderBlockWidthProperty : Property {
    using Value = Pair<Css::LineWidth>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_WIDTH, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockWidthProperty>(
                self(),
                Value{
                    specifyValue<Css::LineWidth>(_logicalBorder(c, LogicalSide::BLOCK_START).width),
                    specifyValue<Css::LineWidth>(_logicalBorder(c, LogicalSide::BLOCK_END).width),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderWidth(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value.v0),
            _physicalBorderWidth(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-start
export struct BorderBlockStartProperty : Property {
    using Value = Css::Border;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_START, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockStartProperty>(self(), specifyValue<Value>(_logicalBorder(c, LogicalSide::BLOCK_START)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockStartProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockStartProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        Longhands longhands;
        _physicalBorderSide(longhands, registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value);
        return longhands;
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block-end
export struct BorderBlockEndProperty : Property {
    using Value = Css::Border;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK_END, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockEndProperty>(self(), specifyValue<Value>(_logicalBorder(c, LogicalSide::BLOCK_END)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockEndProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockEndProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        Longhands longhands;
        _physicalBorderSide(longhands, registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value);
        return longhands;
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-block
export struct BorderBlockProperty : Property {
    using Value = Css::Border;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_BLOCK, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderBlockProperty>(self(), specifyValue<Value>(_logicalBorder(c, LogicalSide::BLOCK_START)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderBlockProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderBlockProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        Longhands longhands;
        _physicalBorderSide(longhands, registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value);
        _physicalBorderSide(longhands, registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value);
        return longhands;
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-start-color
export struct BorderInlineStartColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_START_COLOR, LOGICAL) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineStartColorProperty>(self(), specifyValue<Css::Color>(_logicalBorder(c, LogicalSide::INLINE_START).color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineStartColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineStartColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderColor(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-end-color
export struct BorderInlineEndColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_END_COLOR, LOGICAL) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineEndColorProperty>(self(), specifyValue<Css::Color>(_logicalBorder(c, LogicalSide::INLINE_END).color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineEndColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineEndColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderColor(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-color
export struct BorderInlineColorProperty : Property {
    using Value = Pair<Css::Color>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_COLOR, LOGICAL) {}

        InitialValue initialValue() const override {
            return "currentColor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineColorProperty>(
                self(),
                Value{
                    specifyValue<Css::Color>(_logicalBorder(c, LogicalSide::INLINE_START).color),
                    specifyValue<Css::Color>(_logicalBorder(c, LogicalSide::INLINE_END).color),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderColor(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value.v0),
            _physicalBorderColor(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-start-style
export struct BorderInlineStartStyleProperty : Property {
    using Value = Gfx::BorderStyle;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_START_STYLE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineStartStyleProperty>(self(), _logicalBorder(c, LogicalSide::INLINE_START).style);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineStartStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineStartStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderStyle(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-end-style
export struct BorderInlineEndStyleProperty : Property {
    using Value = Gfx::BorderStyle;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_END_STYLE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineEndStyleProperty>(self(), _logicalBorder(c, LogicalSide::INLINE_END).style);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineEndStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineEndStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderStyle(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-style
export struct BorderInlineStyleProperty : Property {
    using Value = Pair<Gfx::BorderStyle>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_STYLE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineStyleProperty>(
                self(),
                Value{
                    _logicalBorder(c, LogicalSide::INLINE_START).style,
                    _logicalBorder(c, LogicalSide::INLINE_END).style,
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineStyleProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderStyle(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value.v0),
            _physicalBorderStyle(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-start-width
export struct BorderInlineStartWidthProperty : Property {
    using Value = Css::LineWidth;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_START_WIDTH, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineStartWidthProperty>(self(), specifyValue<Css::LineWidth>(_logicalBorder(c, LogicalSide::INLINE_START).width));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineStartWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineStartWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderWidth(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-end-width
export struct BorderInlineEndWidthProperty : Property {
    using Value = Css::LineWidth;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_END_WIDTH, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineEndWidthProperty>(self(), specifyValue<Css::LineWidth>(_logicalBorder(c, LogicalSide::INLINE_END).width));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineEndWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineEndWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderWidth(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-width
export struct BorderInlineWidthProperty : Property {
    using Value = Pair<Css::LineWidth>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_WIDTH, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineWidthProperty>(
                self(),
                Value{
                    specifyValue<Css::LineWidth>(_logicalBorder(c, LogicalSide::INLINE_START).width),
                    specifyValue<Css::LineWidth>(_logicalBorder(c, LogicalSide::INLINE_END).width),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineWidthProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineWidthProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderWidth(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value.v0),
            _physicalBorderWidth(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-start
export struct BorderInlineStartProperty : Property {
    using Value = Css::Border;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_START, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineStartProperty>(self(), specifyValue<Value>(_logicalBorder(c, LogicalSide::INLINE_START)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineStartProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineStartProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        Longhands longhands;
        _physicalBorderSide(longhands, registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value);
        return longhands;
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline-end
export struct BorderInlineEndProperty : Property {
    using Value = Css::Border;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE_END, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineEndProperty>(self(), specifyValue<Value>(_logicalBorder(c, LogicalSide::INLINE_END)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineEndProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineEndProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        Longhands longhands;
        _physicalBorderSide(longhands, registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value);
        return longhands;
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-inline
export struct BorderInlineProperty : Property {
    using Value = Css::Border;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_INLINE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "medium none currentcolor"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderInlineProperty>(self(), specifyValue<Value>(_logicalBorder(c, LogicalSide::INLINE_START)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderInlineProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderInlineProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        Longhands longhands;
        _physicalBorderSide(longhands, registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value);
        _physicalBorderSide(longhands, registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value);
        return longhands;
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

static Pair<Css::LengthPercentage> _physicalBorderRadius(ComputedValues const& c, PhysicalCorner corner) {
    auto const& radii = c.borders->radii;
    switch (corner) {
    case PhysicalCorner::TOP_LEFT:
        return {specifyValue<Css::LengthPercentage>(radii.b), specifyValue<Css::LengthPercentage>(radii.a)};
    case PhysicalCorner::TOP_RIGHT:
        return {specifyValue<Css::LengthPercentage>(radii.c), specifyValue<Css::LengthPercentage>(radii.d)};
    case PhysicalCorner::BOTTOM_RIGHT:
        return {specifyValue<Css::LengthPercentage>(radii.f), specifyValue<Css::LengthPercentage>(radii.e)};
    case PhysicalCorner::BOTTOM_LEFT:
        return {specifyValue<Css::LengthPercentage>(radii.g), specifyValue<Css::LengthPercentage>(radii.h)};
    }
    unreachable();
}

static Rc<Property> _physicalBorderRadius(RegisteredPropertySet& registry, PhysicalCorner corner, Pair<Css::LengthPercentage> value) {
    switch (corner) {
    case PhysicalCorner::TOP_LEFT:
        return makeRc<BorderTopLeftRadiusProperty>(registry.resolveRegistration(Properties::BORDER_TOP_LEFT_RADIUS, {}).expect(), std::move(value));
    case PhysicalCorner::TOP_RIGHT:
        return makeRc<BorderTopRightRadiusProperty>(registry.resolveRegistration(Properties::BORDER_TOP_RIGHT_RADIUS, {}).expect(), std::move(value));
    case PhysicalCorner::BOTTOM_RIGHT:
        return makeRc<BorderBottomRightRadiusProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_RIGHT_RADIUS, {}).expect(), std::move(value));
    case PhysicalCorner::BOTTOM_LEFT:
        return makeRc<BorderBottomLeftRadiusProperty>(registry.resolveRegistration(Properties::BORDER_BOTTOM_LEFT_RADIUS, {}).expect(), std::move(value));
    }
    unreachable();
}

// https://drafts.csswg.org/css-logical/#propdef-border-start-start-radius
export struct BorderStartStartRadiusProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_START_START_RADIUS, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderStartStartRadiusProperty>(self(), _physicalBorderRadius(c, toPhysicalCorner(LogicalCorner::START_START, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderStartStartRadiusProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderStartStartRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderRadius(registry, toPhysicalCorner(LogicalCorner::START_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-start-end-radius
export struct BorderStartEndRadiusProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_START_END_RADIUS, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderStartEndRadiusProperty>(self(), _physicalBorderRadius(c, toPhysicalCorner(LogicalCorner::START_END, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderStartEndRadiusProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderStartEndRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderRadius(registry, toPhysicalCorner(LogicalCorner::START_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-end-start-radius
export struct BorderEndStartRadiusProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_END_START_RADIUS, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderEndStartRadiusProperty>(self(), _physicalBorderRadius(c, toPhysicalCorner(LogicalCorner::END_START, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderEndStartRadiusProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderEndStartRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderRadius(registry, toPhysicalCorner(LogicalCorner::END_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-border-end-end-radius
export struct BorderEndEndRadiusProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BORDER_END_END_RADIUS, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderEndEndRadiusProperty>(self(), _physicalBorderRadius(c, toPhysicalCorner(LogicalCorner::END_END, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderEndEndRadiusProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderEndEndRadiusProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalBorderRadius(registry, toPhysicalCorner(LogicalCorner::END_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// MARK: Borders - Table -------------------------------------------------------

// https://drafts.csswg.org/css-tables-3/#border-collapse-property
export struct BorderCollapseProperty : Property {
    using Value = Css::BorderCollapse;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_COLLAPSE, {INHERITED, BULK_INHERITED}) {}

        InitialValue initialValue() const override {
            return "separate"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderCollapseProperty>(self(), c.table->collapse);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderCollapseProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderCollapseProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.table.cow().collapse = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-tables-3/#propdef-border-spacing
export struct BorderSpacingProperty : Property {
    using Value = Pair<Css::Length>;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BORDER_SPACING, {INHERITED, BULK_INHERITED}) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BorderSpacingProperty>(
                self(),
                Value{
                    specifyValue<Css::Length>(c.table->spacing.horizontal),
                    specifyValue<Css::Length>(c.table->spacing.vertical),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BorderSpacingProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BorderSpacingProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.table.cow().spacing = {
            computeValue(_value.v0, cx),
            computeValue(_value.v1, cx),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

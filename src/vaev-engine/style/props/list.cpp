module;

#include <karm/macros>

export module Vaev.Engine:style.props.list;

import :style.props.base;
import :style.values.keywords;
import :style.values.primitives;

using namespace Karm::Literals;

namespace Vaev::Style {

// https://www.w3.org/TR/css-lists-3/#propdef-list-style-image
struct ListStyleImageProperty : Property {
    using Value = Css::ListImage;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::LIST_STYLE_IMAGE, {INHERITED, BULK_INHERITED}) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        void inherit(ComputedValues const& parent, ComputedValues& child) const override {
            child.list.cow().image = parent.list->image;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<ListStyleImageProperty>(self(), c.list->image);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            auto value = try$(parseValue<Css::ListImage>(c));
            return Ok(makeRc<ListStyleImageProperty>(self(), value));
        }
    };

    Value _value;

    ListStyleImageProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply(ComputedValues const&, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.list.cow().image = _value;
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-lists-3/#propdef-list-style-type
struct ListStyleTypeProperty : Property {
    using Value = Css::ListType;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::LIST_STYLE_TYPE, {INHERITED, BULK_INHERITED}) {}

        InitialValue initialValue() const override {
            return "disc"s;
        }

        void inherit(ComputedValues const& parent, ComputedValues& child) const override {
            child.list.cow().type = parent.list->type;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<ListStyleTypeProperty>(self(), c.list->type);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            auto value = try$(parseValue<Css::ListType>(c));
            return Ok(makeRc<ListStyleTypeProperty>(self(), value));
        }
    };

    Value _value;

    ListStyleTypeProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply(ComputedValues const&, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.list.cow().type = _value;
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-lists-3/#list-style-position-property
struct ListStylePositionProperty : Property {
    using Value = Css::ListPosition;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::LIST_STYLE_POSITION, {INHERITED, BULK_INHERITED}) {}

        InitialValue initialValue() const override {
            return "outside"s;
        }

        void inherit(ComputedValues const& parent, ComputedValues& child) const override {
            child.list.cow().position = parent.list->position;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<ListStylePositionProperty>(self(), c.list->position);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            auto value = try$(parseValue<Css::ListPosition>(c));
            return Ok(makeRc<ListStylePositionProperty>(self(), value));
        }
    };

    Value _value;

    ListStylePositionProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply(ComputedValues const&, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.list.cow().position = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-lists-3/#propdef-list-style
struct ListStyleProperty : Property {
    struct Value {
        Css::ListImage image = Keywords::NONE;
        Css::ListType type = Css::CustomIdent{"disc"_sym};
        Css::ListPosition position = Keywords::OUTSIDE;

        void repr(Io::Emit& e) const {
            e("(list-style {} {} {})", image, type, position);
        }
    };

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::LIST_STYLE, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "outside none disc"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<ListStyleProperty>(
                self(),
                Value{
                    c.list->image,
                    c.list->type,
                    c.list->position,
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            Value value;
            while (not c.ended()) {
                // None is ambiguous, as none is a valid value for both list-style-image and list-style-type.
                // FIXME: There is a thing about setting only the one that was
                //        not set yet, but we need better parseValue infra for that.
                if (parseValue<Keywords::None>(c)) {
                    value.type = Keywords::NONE;
                    value.image = Keywords::NONE;
                    continue;
                }

                if (auto image = parseValue<Css::ListImage>(c)) {
                    value.image = image.take();
                    continue;
                }

                if (auto type = parseValue<Css::ListType>(c)) {
                    value.type = type.take();
                    continue;
                }

                if (auto position = parseValue<Css::ListPosition>(c)) {
                    value.position = position.take();
                    continue;
                }

                return Error::invalidData("unexpected token");
            }
            return Ok(makeRc<ListStyleProperty>(self(), std::move(value)));
        }
    };

    Value _value;

    ListStyleProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<ListStyleImageProperty>(registry.resolveRegistration(Properties::LIST_STYLE_IMAGE, {}).expect(), _value.image),
            makeRc<ListStyleTypeProperty>(registry.resolveRegistration(Properties::LIST_STYLE_TYPE, {}).expect(), _value.type),
            makeRc<ListStylePositionProperty>(registry.resolveRegistration(Properties::LIST_STYLE_POSITION, {}).expect(), _value.position),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/css-lists-3/#propdef-marker-side
struct MarkerSideProperty : Property {
    using Value = Css::MarkerSide;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::MARKER_SIDE, {INHERITED, BULK_INHERITED}) {}

        InitialValue initialValue() const override {
            return "match-self"s;
        }

        void inherit(ComputedValues const& parent, ComputedValues& child) const override {
            child.list.cow().markerSide = parent.list->markerSide;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarkerSideProperty>(self(), c.list->markerSide);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            auto value = try$(parseValue<Css::MarkerSide>(c));
            return Ok(makeRc<MarkerSideProperty>(self(), value));
        }
    };

    Value _value;

    MarkerSideProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply(ComputedValues const&, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.list.cow().markerSide = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

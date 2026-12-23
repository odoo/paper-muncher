module;

#include <karm/macros>

export module Vaev.Engine:style.props.background;

import Karm.Core;
import :css.parser;
import :css.values.backgrounds;
import :css.values.base;
import :style.computed;
import :style.props.base;
import :style.values.backgrounds;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// MARK: Background Color ------------------------------------------------------

// https://www.w3.org/TR/CSS22/colors.html#propdef-background-color
export struct BackgroundColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BACKGROUND_COLOR) {}

        InitialValue initialValue() const override {
            return "transparent"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BackgroundColorProperty>(self(), specifyValue<Value>(c.backgrounds->color));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BackgroundColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BackgroundColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.backgrounds.cow().color = computeValue(_value, c.color);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// MARK: Background Image ------------------------------------------------------

// https://www.w3.org/TR/CSS22/colors.html#propdef-background-attachment
export struct BackgroundAttachmentProperty : Property {
    using Value = Vec<Css::BackgroundAttachment>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BACKGROUND_ATTACHMENT) {}

        InitialValue initialValue() const override {
            return "scroll"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            Vec<Css::BackgroundAttachment> layers;
            for (auto const& l : c.backgrounds->layers)
                layers.pushBack(l.attachment);
            return makeRc<BackgroundAttachmentProperty>(self(), std::move(layers));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {

            Vec<Css::BackgroundAttachment> value;
            while (not c.ended()) {
                value.pushBack(try$(parseValue<Css::BackgroundAttachment>(c)));
                eatWhitespace(c);
            }

            return Ok(makeRc<BackgroundAttachmentProperty>(self(), std::move(value)));
        }
    };

    Value _value;

    BackgroundAttachmentProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        auto& layers = c.backgrounds.cow().layers;
        layers.resize(max(layers.len(), _value.len()));
        for (usize i = 0; i < _value.len(); ++i)
            layers[i].attachment = _value[i];
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/CSS22/colors.html#propdef-background-image
export struct BackgroundImageProperty : Property {
    using Value = Vec<Css::Image>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BACKGROUND_IMAGE) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        // NOTE: The parser isn't implemented yet, so it can't read initial().
        Rc<Property> initial() const override {
            return makeRc<BackgroundImageProperty>(self(), Vec<Css::Image>{});
        }

        Rc<Property> load(ComputedValues const&) const override {
            return makeRc<BackgroundImageProperty>(self(), Vec<Css::Image>{});
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>&) const override {
            // TODO
            return Ok(makeRc<BackgroundImageProperty>(self(), Vec<Css::Image>{}));
        }
    };

    Value _value;

    BackgroundImageProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply(ComputedValues const&, ComputedValues&, [[maybe_unused]] ComputationContext const& cx) const override {
        // TODO
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/CSS22/colors.html#propdef-background-position
export struct BackgroundPositionProperty : Property {
    using Value = Vec<Css::BackgroundPosition>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BACKGROUND_POSITION) {}

        InitialValue initialValue() const override {
            return "0% 0%"s;
        }

        // NOTE: The parser isn't implemented yet, so it can't read initial().
        Rc<Property> initial() const override {
            return makeRc<BackgroundPositionProperty>(self(), Vec<Css::BackgroundPosition>{});
        }

        Rc<Property> load(ComputedValues const&) const override {
            return makeRc<BackgroundPositionProperty>(self(), Vec<Css::BackgroundPosition>{});
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>&) const override {
            // TODO
            return Ok(makeRc<BackgroundPositionProperty>(self(), Vec<Css::BackgroundPosition>{}));
        }
    };

    Value _value;

    BackgroundPositionProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply(ComputedValues const&, ComputedValues&, [[maybe_unused]] ComputationContext const& cx) const override {
        // TODO
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://www.w3.org/TR/CSS22/colors.html#propdef-background-repeat
export struct BackgroundRepeatProperty : Property {
    using Value = Vec<Css::BackgroundRepeat>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::BACKGROUND_REPEAT) {}

        InitialValue initialValue() const override {
            return "repeat"s;
        }

        // NOTE: The parser isn't implemented yet, so it can't read initial().
        Rc<Property> initial() const override {
            return makeRc<BackgroundRepeatProperty>(self(), Vec<Css::BackgroundRepeat>{Css::BackgroundRepeat::REPEAT});
        }

        Rc<Property> load(ComputedValues const&) const override {
            // TODO
            return makeRc<BackgroundRepeatProperty>(self(), Vec<Css::BackgroundRepeat>{Css::BackgroundRepeat::REPEAT});
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>&) const override {
            // TODO
            return Ok(makeRc<BackgroundRepeatProperty>(self(), Vec<Css::BackgroundRepeat>{}));
        }
    };

    Value _value;

    BackgroundRepeatProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration),
          _value(std::move(value)) {}

    void apply(ComputedValues const&, ComputedValues&, [[maybe_unused]] ComputationContext const& cx) const override {
        // TODO
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#background
export struct BackgroundProperty : Property {
    struct Value {
        Css::Color color = Gfx::ALPHA;
        Vec<Css::BackgroundLayer> layers = {};

        void repr(Io::Emit& e) const {
            e("(background");
            e(" color={}", color);
            e(" layers={}", layers);
            e(")");
        }
    };

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BACKGROUND, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "transparent"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<BackgroundProperty>(self(), [&] {
                Value value{specifyValue<Css::Color>(c.backgrounds->color), {}};
                for (auto const& layer : c.backgrounds->layers)
                    value.layers.pushBack(specifyValue<Css::BackgroundLayer>(layer));
                return value;
            }());
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            Value value;

            // FIXME: Only the background color is parsed, the other components of the shorthand are ignored.
            while (not c.ended()) {
                auto save = c;
                if (auto color = parseValue<Css::Color>(c)) {
                    value.color = color.take();
                    break;
                }
                c = save;
                c.next();
            }
            c.next(c.rem());

            return Ok(makeRc<BackgroundProperty>(self(), std::move(value)));
        }
    };

    Value _value;

    BackgroundProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<BackgroundColorProperty>(
                registry.resolveRegistration(Properties::BACKGROUND_COLOR, {}).take(),
                _value.color
            ),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-color/#the-color-property
export struct ColorProperty : Property {
    using Value = Css::Color;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::COLOR, INHERITED) {}

        InitialValue initialValue() const override {
            return "CanvasText"s;
        }

        void inherit(ComputedValues const& parent, ComputedValues& child) const override {
            child.color = parent.color;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<ColorProperty>(self(), c.color);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<ColorProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    ColorProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply(ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        // In the color property, the used value of currentcolor is the resolved inherited value.
        c.color = toUsed(_value, parent.color);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-backgrounds/#propdef-box-shadow
export struct BoxShadowProperty : Property {
    using Value = Union<Keywords::None, Css::CommaSeparated<Css::Shadow>>;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::BOX_SHADOW) {}

        InitialValue initialValue() const override {
            return "none"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            if (isEmpty(c.backgrounds->boxShadow)) {
                return makeRc<BoxShadowProperty>(self(), Keywords::NONE);
            } else {
                Css::CommaSeparated<Css::Shadow> shadows = {c.backgrounds->boxShadow.len()};
                for (auto const& shadow : c.backgrounds->boxShadow)
                    shadows.pushBack(specifyValue<Css::Shadow>(shadow));
                return makeRc<BoxShadowProperty>(self(), std::move(shadows));
            }
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<BoxShadowProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    BoxShadowProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply(ComputedValues const&, ComputedValues& c, ComputationContext const& cx) const override {
        c.backgrounds.cow().boxShadow = _value.visit(
            [](Keywords::None) -> Vec<Shadow> {
                return {};
            },
            [&](Css::CommaSeparated<Css::Shadow> const& shadows) {
                Vec<Shadow> computed = {shadows.len()};
                for (auto const& shadow : shadows) {
                    computed.pushBack(computeValue(shadow, cx, c.color));
                }
                return computed;
            }
        );
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

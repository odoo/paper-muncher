module;

#include <karm/macros>

export module Vaev.Engine:style.props.margin;

import Karm.Core;
import :css.parser;
import :style.computed;
import :style.props.base;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// https://drafts.csswg.org/css-box-4/#propdef-margin-top
export struct MarginTopProperty : Property {
    using Value = Css::Margin;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_TOP) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginTopProperty>(self(), specifyValue<Value>(c.margin->top));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginTopProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginTopProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.margin.cow().top = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-box-4/#propdef-margin-right
export struct MarginRightProperty : Property {
    using Value = MarginTopProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_RIGHT) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginRightProperty>(self(), specifyValue<Value>(c.margin->end));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginRightProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginRightProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.margin.cow().end = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-box-4/#propdef-margin-bottom
export struct MarginBottomProperty : Property {
    using Value = MarginTopProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_BOTTOM) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginBottomProperty>(self(), specifyValue<Value>(c.margin->bottom));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginBottomProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginBottomProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.margin.cow().bottom = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-box-4/#propdef-margin-left
export struct MarginLeftProperty : Property {
    using Value = MarginTopProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_LEFT) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginLeftProperty>(self(), specifyValue<Value>(c.margin->start));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginLeftProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginLeftProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.margin.cow().start = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-box-4/#margin-shorthand
export struct MarginProperty : Property {
    using Value = Math::Insets<MarginTopProperty::Value>;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::MARGIN, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginProperty>(self(), specifyValue<Value>(*c.margin));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<MarginTopProperty>(registry.resolveRegistration(Properties::MARGIN_TOP, {}).expect(), _value.top),
            makeRc<MarginBottomProperty>(registry.resolveRegistration(Properties::MARGIN_BOTTOM, {}).expect(), _value.bottom),
            makeRc<MarginLeftProperty>(registry.resolveRegistration(Properties::MARGIN_LEFT, {}).expect(), _value.start),
            makeRc<MarginRightProperty>(registry.resolveRegistration(Properties::MARGIN_RIGHT, {}).expect(), _value.end),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

static Rc<Property> _physicalMargin(RegisteredPropertySet& registry, PhysicalSide side, MarginTopProperty::Value value) {
    switch (side) {
    case PhysicalSide::TOP:
        return makeRc<MarginTopProperty>(registry.resolveRegistration(Properties::MARGIN_TOP, {}).expect(), std::move(value));
    case PhysicalSide::RIGHT:
        return makeRc<MarginRightProperty>(registry.resolveRegistration(Properties::MARGIN_RIGHT, {}).expect(), std::move(value));
    case PhysicalSide::BOTTOM:
        return makeRc<MarginBottomProperty>(registry.resolveRegistration(Properties::MARGIN_BOTTOM, {}).expect(), std::move(value));
    case PhysicalSide::LEFT:
        return makeRc<MarginLeftProperty>(registry.resolveRegistration(Properties::MARGIN_LEFT, {}).expect(), std::move(value));
    }
    unreachable();
}

// https://drafts.csswg.org/css-logical/#propdef-margin-inline-start
export struct MarginInlineStartProperty : Property {
    using Value = MarginTopProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_INLINE_START, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginInlineStartProperty>(self(), specifyValue<Value>(logicalInset(*c.margin, LogicalSide::INLINE_START, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginInlineStartProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginInlineStartProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalMargin(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-margin-inline-end
export struct MarginInlineEndProperty : Property {
    using Value = MarginTopProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_INLINE_END, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginInlineEndProperty>(self(), specifyValue<Value>(logicalInset(*c.margin, LogicalSide::INLINE_END, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginInlineEndProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginInlineEndProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalMargin(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-margin-inline
export struct MarginInlineProperty : Property {
    using Value = Pair<MarginTopProperty::Value>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_INLINE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginInlineProperty>(
                self(),
                Value{
                    specifyValue<MarginTopProperty::Value>(logicalInset(*c.margin, LogicalSide::INLINE_START, c.writingMode, c.direction)),
                    specifyValue<MarginTopProperty::Value>(logicalInset(*c.margin, LogicalSide::INLINE_END, c.writingMode, c.direction)),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginInlineProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginInlineProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalMargin(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value.v0),
            _physicalMargin(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-margin-block-start
export struct MarginBlockStartProperty : Property {
    using Value = MarginTopProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_BLOCK_START, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginBlockStartProperty>(self(), specifyValue<Value>(logicalInset(*c.margin, LogicalSide::BLOCK_START, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginBlockStartProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginBlockStartProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalMargin(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-margin-block-end
export struct MarginBlockEndProperty : Property {
    using Value = MarginTopProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_BLOCK_END, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginBlockEndProperty>(self(), specifyValue<Value>(logicalInset(*c.margin, LogicalSide::BLOCK_END, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginBlockEndProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginBlockEndProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalMargin(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-margin-block
export struct MarginBlockProperty : Property {
    using Value = MarginInlineProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::MARGIN_BLOCK, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<MarginBlockProperty>(
                self(),
                Value{
                    specifyValue<MarginTopProperty::Value>(logicalInset(*c.margin, LogicalSide::BLOCK_START, c.writingMode, c.direction)),
                    specifyValue<MarginTopProperty::Value>(logicalInset(*c.margin, LogicalSide::BLOCK_END, c.writingMode, c.direction)),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<MarginBlockProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    MarginBlockProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalMargin(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value.v0),
            _physicalMargin(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

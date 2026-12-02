module;

#include <karm/macros>

export module Vaev.Engine:style.props.padding;

import Karm.Core;
import :css.parser;
import :style.computed;
import :style.props.base;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// MARK: Padding ---------------------------------------------------------------

// https://www.w3.org/TR/css-box-3/#propdef-padding

export struct PaddingTopProperty : Property {
    using Value = Css::LengthPercentage;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_TOP) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingTopProperty>(self(), specifyValue<Value>(c.padding->top));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingTopProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingTopProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.padding.cow().top = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

export struct PaddingRightProperty : Property {
    using Value = Css::LengthPercentage;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_RIGHT) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingRightProperty>(self(), specifyValue<Value>(c.padding->end));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingRightProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingRightProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.padding.cow().end = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

export struct PaddingBottomProperty : Property {
    using Value = Css::LengthPercentage;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_BOTTOM) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingBottomProperty>(self(), specifyValue<Value>(c.padding->bottom));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingBottomProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingBottomProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.padding.cow().bottom = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

export struct PaddingLeftProperty : Property {
    using Value = Css::LengthPercentage;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_LEFT) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingLeftProperty>(self(), specifyValue<Value>(c.padding->start));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingLeftProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingLeftProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.padding.cow().start = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

static Rc<Property> _physicalPadding(RegisteredPropertySet& registry, PhysicalSide side, Css::LengthPercentage value) {
    switch (side) {
    case PhysicalSide::TOP:
        return makeRc<PaddingTopProperty>(registry.resolveRegistration(Properties::PADDING_TOP, {}).expect(), std::move(value));
    case PhysicalSide::RIGHT:
        return makeRc<PaddingRightProperty>(registry.resolveRegistration(Properties::PADDING_RIGHT, {}).expect(), std::move(value));
    case PhysicalSide::BOTTOM:
        return makeRc<PaddingBottomProperty>(registry.resolveRegistration(Properties::PADDING_BOTTOM, {}).expect(), std::move(value));
    case PhysicalSide::LEFT:
        return makeRc<PaddingLeftProperty>(registry.resolveRegistration(Properties::PADDING_LEFT, {}).expect(), std::move(value));
    }
    unreachable();
}

// https://drafts.csswg.org/css-logical/#propdef-padding-inline-start
export struct PaddingInlineStartProperty : Property {
    using Value = Css::LengthPercentage;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_INLINE_START, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingInlineStartProperty>(self(), specifyValue<Value>(logicalInset(*c.padding, LogicalSide::INLINE_START, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingInlineStartProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingInlineStartProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalPadding(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-padding-inline-end
export struct PaddingInlineEndProperty : Property {
    using Value = Css::LengthPercentage;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_INLINE_END, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingInlineEndProperty>(self(), specifyValue<Value>(logicalInset(*c.padding, LogicalSide::INLINE_END, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingInlineEndProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingInlineEndProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalPadding(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-padding-inline
export struct PaddingInlineProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_INLINE, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingInlineProperty>(
                self(),
                Value{
                    specifyValue<Css::LengthPercentage>(logicalInset(*c.padding, LogicalSide::INLINE_START, c.writingMode, c.direction)),
                    specifyValue<Css::LengthPercentage>(logicalInset(*c.padding, LogicalSide::INLINE_END, c.writingMode, c.direction)),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingInlineProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingInlineProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalPadding(registry, toPhysicalSide(LogicalSide::INLINE_START, child.writingMode, child.direction), _value.v0),
            _physicalPadding(registry, toPhysicalSide(LogicalSide::INLINE_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-padding-block-start
export struct PaddingBlockStartProperty : Property {
    using Value = Css::LengthPercentage;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_BLOCK_START, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingBlockStartProperty>(self(), specifyValue<Value>(logicalInset(*c.padding, LogicalSide::BLOCK_START, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingBlockStartProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingBlockStartProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalPadding(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-padding-block-end
export struct PaddingBlockEndProperty : Property {
    using Value = Css::LengthPercentage;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_BLOCK_END, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingBlockEndProperty>(self(), specifyValue<Value>(logicalInset(*c.padding, LogicalSide::BLOCK_END, c.writingMode, c.direction)));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingBlockEndProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingBlockEndProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalPadding(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value),
        };
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-logical/#propdef-padding-block
export struct PaddingBlockProperty : Property {
    using Value = Pair<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::PADDING_BLOCK, LOGICAL) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingBlockProperty>(
                self(),
                Value{
                    specifyValue<Css::LengthPercentage>(logicalInset(*c.padding, LogicalSide::BLOCK_START, c.writingMode, c.direction)),
                    specifyValue<Css::LengthPercentage>(logicalInset(*c.padding, LogicalSide::BLOCK_END, c.writingMode, c.direction)),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingBlockProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingBlockProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues& child) const override {
        return {
            _physicalPadding(registry, toPhysicalSide(LogicalSide::BLOCK_START, child.writingMode, child.direction), _value.v0),
            _physicalPadding(registry, toPhysicalSide(LogicalSide::BLOCK_END, child.writingMode, child.direction), _value.v1),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

export struct PaddingProperty : Property {
    using Value = Math::Insets<Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::PADDING, SHORTHAND) {}

        InitialValue initialValue() const override {
            return "0"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<PaddingProperty>(self(), specifyValue<Value>(*c.padding));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<PaddingProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    PaddingProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<PaddingTopProperty>(registry.resolveRegistration(Properties::PADDING_TOP, {}).expect(), _value.top),
            makeRc<PaddingRightProperty>(registry.resolveRegistration(Properties::PADDING_RIGHT, {}).expect(), _value.end),
            makeRc<PaddingBottomProperty>(registry.resolveRegistration(Properties::PADDING_BOTTOM, {}).expect(), _value.bottom),
            makeRc<PaddingLeftProperty>(registry.resolveRegistration(Properties::PADDING_LEFT, {}).expect(), _value.start),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

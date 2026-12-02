module;

#include <karm/macros>

export module Vaev.Engine:style.props.align;

import Karm.Core;
import :style.props.base;
import :css.parser;
import :style.computed;
import :style.values.keywords;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// MARK: Align -----------------------------------------------------------------
// https://drafts.csswg.org/css-align-3

// https://drafts.csswg.org/css-align-3/#propdef-align-content
export struct AlignContentProperty : Property {
    using Value = Css::Align;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::ALIGN_CONTENT) {}

        InitialValue initialValue() const override {
            return "normal"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<AlignContentProperty>(self(), c.aligns.alignContent);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<AlignContentProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    AlignContentProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.aligns.alignContent = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-align-3/#propdef-justify-content
export struct JustifyContentProperty : Property {
    using Value = Css::Align;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::JUSTIFY_CONTENT) {}

        InitialValue initialValue() const override {
            return "normal"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<JustifyContentProperty>(self(), c.aligns.justifyContent);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<JustifyContentProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    JustifyContentProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.aligns.justifyContent = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-align-3/#propdef-justify-self
export struct JustifySelfProperty : Property {
    using Value = Css::Align;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::JUSTIFY_SELF) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<JustifySelfProperty>(self(), c.aligns.justifySelf);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<JustifySelfProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    JustifySelfProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.aligns.justifySelf = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-align-3/#propdef-align-self
export struct AlignSelfProperty : Property {
    using Value = Css::Align;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::ALIGN_SELF) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<AlignSelfProperty>(self(), c.aligns.alignSelf);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<AlignSelfProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    AlignSelfProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.aligns.alignSelf = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-align-3/#propdef-justify-items
export struct JustifyItemsProperty : Property {
    using Value = Css::Align;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::JUSTIFY_ITEMS) {}

        InitialValue initialValue() const override {
            return "legacy"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<JustifyItemsProperty>(self(), c.aligns.justifyItems);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<JustifyItemsProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    JustifyItemsProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.aligns.justifyItems = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-align-3/#propdef-align-items
export struct AlignItemsProperty : Property {
    using Value = Css::Align;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::ALIGN_ITEMS) {}

        InitialValue initialValue() const override {
            return "normal"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<AlignItemsProperty>(self(), c.aligns.alignItems);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<AlignItemsProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    AlignItemsProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.aligns.alignItems = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-align-3/#column-row-gap
export struct RowGapProperty : Property {
    using Value = Union<
        Keywords::Normal,
        Css::LengthPercentage>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::ROW_GAP) {}

        InitialValue initialValue() const override {
            return "normal"s;
        }

        // https://drafts.csswg.org/css-align-3/#gap-legacy
        SmallVec<Symbol, 1> legacyNameAlias() const override {
            return {"grid-row-gap"_sym};
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<RowGapProperty>(self(), specifyValue<Value>(c.gaps->row));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<RowGapProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    RowGapProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.gaps.cow().row = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-align-3/#column-row-gap
export struct ColumnGapProperty : Property {
    using Value = RowGapProperty::Value;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::COLUMN_GAP) {}

        InitialValue initialValue() const override {
            return "normal"s;
        }

        // https://drafts.csswg.org/css-align-3/#gap-legacy
        SmallVec<Symbol, 1> legacyNameAlias() const override {
            return {"grid-column-gap"_sym};
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<ColumnGapProperty>(self(), specifyValue<Value>(c.gaps->col));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<ColumnGapProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    ColumnGapProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.gaps.cow().col = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

export struct GapProperty : Property {
    struct Value {
        RowGapProperty::Value row = Keywords::NORMAL;
        RowGapProperty::Value col = Keywords::NORMAL;

        void repr(Io::Emit& e) const {
            e("(gaps {} {})", row, col);
        }
    };

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::GAP) {}

        InitialValue initialValue() const override {
            return "normal"s;
        }

        // https://drafts.csswg.org/css-align-3/#gap-legacy
        SmallVec<Symbol, 1> legacyNameAlias() const override {
            return {"grid-gap"_sym};
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<GapProperty>(
                self(),
                Value{
                    specifyValue<RowGapProperty::Value>(c.gaps->row),
                    specifyValue<RowGapProperty::Value>(c.gaps->col),
                }
            );
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            auto rowGap = try$(parseValue<RowGapProperty::Value>(c));
            eatWhitespace(c);
            auto colGap = parseValue<RowGapProperty::Value>(c);

            if (not colGap)
                return Ok(makeRc<GapProperty>(self(), Value{rowGap, rowGap}));
            return Ok(makeRc<GapProperty>(self(), Value{rowGap, colGap.take()}));
        }
    };

    Value _value;

    GapProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    Longhands expand(RegisteredPropertySet& registry, ComputedValues const&, ComputedValues&) const override {
        return {
            makeRc<RowGapProperty>(registry.resolveRegistration(Properties::ROW_GAP, {}).expect(), _value.row),
            makeRc<ColumnGapProperty>(registry.resolveRegistration(Properties::COLUMN_GAP, {}).expect(), _value.col),
        };
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

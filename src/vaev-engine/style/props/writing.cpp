module;

#include <karm/macros>

export module Vaev.Engine:style.props.writing;

import Karm.Core;
import :css.parser;
import :style.computed;
import :style.props.base;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// https://drafts.csswg.org/css-writing-modes-4/#propdef-writing-mode
export struct WritingModeProperty : Property {
    using Value = Css::WritingMode;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::WRITING_MODE, INHERITED) {}

        ComputationPhase computationPhase() const override {
            return ComputationPhase::WRITING_MODE;
        }

        InitialValue initialValue() const override {
            return "horizontal-tb"s;
        }

        void inherit(ComputedValues const& parent, ComputedValues& child) const override {
            child.writingMode = parent.writingMode;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<WritingModeProperty>(self(), c.writingMode);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<WritingModeProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    WritingModeProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.writingMode = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

// https://drafts.csswg.org/css-writing-modes-4/#propdef-direction
export struct DirectionProperty : Property {
    using Value = Css::Direction;

    struct Registration : Property::Registration {
        Registration()
            : Property::Registration(Properties::DIRECTION, {INHERITED, ALL_EXCLUDED}) {}

        ComputationPhase computationPhase() const override {
            return ComputationPhase::WRITING_MODE;
        }

        InitialValue initialValue() const override {
            return "ltr"s;
        }

        void inherit(ComputedValues const& parent, ComputedValues& child) const override {
            child.direction = parent.direction;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<DirectionProperty>(self(), c.direction);
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<DirectionProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    DirectionProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, [[maybe_unused]] ComputationContext const& cx) const override {
        c.direction = _value;
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

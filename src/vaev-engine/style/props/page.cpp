module;

#include <karm/macros>

export module Vaev.Engine:style.props.page;

import Karm.Core;
import :css.parser;
import :style.computed;
import :style.props.base;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// https://drafts.csswg.org/css-page/#page-size-prop
export struct SizeProperty : Property {
    // TODO: <page-size>
    using Value = Union<Pair<Css::Length>, Keywords::Auto>;

    struct Registration : Property::Registration {
        Registration() : Property::Registration(Properties::SIZE) {}

        InitialValue initialValue() const override {
            return "auto"s;
        }

        Rc<Property> load(ComputedValues const& c) const override {
            return makeRc<SizeProperty>(self(), specifyValue<Value>(c.page->size));
        }

        Res<Rc<Property>> parse(Cursor<Css::Sst>& c) const override {
            return Ok(makeRc<SizeProperty>(self(), try$(parseValue<Value>(c))));
        }
    };

    Value _value;

    SizeProperty(Rc<Property::Registration> registration, Value value)
        : Property(registration), _value(std::move(value)) {}

    void apply([[maybe_unused]] ComputedValues const& parent, ComputedValues& c, ComputationContext const& cx) const override {
        c.page.cow().size = computeValue(_value, cx);
    }

    Res<> serialize(Io::TextWriter& w) const override {
        return Css::serializeValue(w, _value);
    }

    void repr(Io::Emit& e) const override {
        e("{}", _value);
    }
};

} // namespace Vaev::Style

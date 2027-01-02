module;

#include <karm/macros>

export module Vaev.Engine:css.values.numeric;

import Karm.Core;

import :css.lexer;
import :css.parser;
import :css.values.base;
import :css.values.calc;
import :css.values.unitValue;

using namespace Karm;

// https://drafts.csswg.org/css-values/#numeric-types

namespace Vaev::Css {

// MARK: Typed Unit Value ------------------------------------------------------

export struct UnitSpec {
    Opt<NumericBaseType> type = NONE;
    bool acceptsPercent = false;
};

export template <UnitSpec SPEC>
struct TypedUnitValue {
    UnitValue _value;

    constexpr TypedUnitValue()
        : _value(0, UnitValue::canonicalUnitOf(SPEC.type)) {}

    constexpr explicit TypedUnitValue(UnitValue value)
        : _value(value) {

        if (not(value.baseType() == SPEC.type or (SPEC.acceptsPercent and value.baseType() == NumericBaseType::PERCENT)))
            panic("unit value has the wrong base type");
    }

    constexpr UnitValue unitValue() const {
        return _value;
    }

    constexpr f64 value() const {
        return _value.value();
    }

    constexpr UnitValue::Unit unit() const {
        return _value.unit();
    }

    constexpr auto operator<=>(TypedUnitValue const&) const = default;

    void repr(Io::Emit& e) const {
        if constexpr (SPEC.type == NumericBaseType::RESOLUTION) {
            if (_value.value() == Math::INF) {
                e("infinite");
                return;
            }
        }
        _value.repr(e);
    }
};

// NOTE: The legacy values don't allow calc, they will get removed at some point.

// https://drafts.csswg.org/css-values/#lengths
export using LegacyLength = TypedUnitValue<{.type = Some(NumericBaseType::LENGTH)}>;

// https://drafts.csswg.org/css-values/#angles
export using LegacyAngle = TypedUnitValue<{.type = Some(NumericBaseType::ANGLE)}>;

// https://drafts.csswg.org/css-values/#percentages
export using LegacyPercentage = TypedUnitValue<{.type = Some(NumericBaseType::PERCENT)}>;

export template <UnitSpec SPEC>
struct ValueParser<TypedUnitValue<SPEC>> {
    static Res<TypedUnitValue<SPEC>> parse(Cursor<Sst>& c) {
        auto maybeBase = parseUnitValue(c, SPEC.type);

        if (maybeBase) {
            return Ok(TypedUnitValue<SPEC>{maybeBase.take()});
        } else if (SPEC.acceptsPercent) {
            return Ok(TypedUnitValue<SPEC>{try$(parseUnitValue(c, Some(NumericBaseType::PERCENT)))});
        } else {
            return *maybeBase.error();
        }
    }
};

export template <UnitSpec SPEC>
struct ValueSerializer<TypedUnitValue<SPEC>> {
    static Res<> serialize(Io::TextWriter& w, TypedUnitValue<SPEC> const& value) {
        return serializeValue(w, value.unitValue());
    }
};

// MARK: Typed Calc ------------------------------------------------------------

export struct CalcSpec {
    Opt<NumericBaseType> type = NONE;
    bool acceptsPercent = false;
    bool acceptsChannels = false;
};

export template <CalcSpec SPEC>
struct TypedCalc {
    static_assert(not SPEC.acceptsPercent or SPEC.type);

    Calc _calc;

    TypedCalc(Unchecked, Calc calc) : _calc(std::move(calc)) {}

    // NOTE: Declared explicitly, the widening constructors below have the copy constructor's
    //       signature when the type isn't mixed, which would otherwise suppress it.
    TypedCalc(TypedCalc const&) = default;
    TypedCalc(TypedCalc&&) = default;
    TypedCalc& operator=(TypedCalc const&) = default;
    TypedCalc& operator=(TypedCalc&&) = default;

    // <length-percentage> = [ <length> | <percentage> ], and likewise for the other mixed types.
    // https://drafts.csswg.org/css-values-4/#mixed-percentages
    TypedCalc(TypedCalc<{.type = SPEC.type}> const& value)
        requires(SPEC.acceptsPercent)
        : _calc(value.calcTree()) {}

    TypedCalc(TypedCalc<{.type = Some(NumericBaseType::PERCENT)}> const& value)
        requires(SPEC.acceptsPercent and SPEC.type != NumericBaseType::PERCENT)
        : _calc(value.calcTree()) {}

    Calc const& calcTree() const {
        return _calc;
    }

    void repr(Io::Emit& e) const {
        e("{}", _calc);
    }
};

// https://drafts.csswg.org/css-values-4/#numbers
export using Number = TypedCalc<{}>;

// https://drafts.csswg.org/css-values-4/#lengths
export using Length = TypedCalc<{.type = Some(NumericBaseType::LENGTH)}>;

// https://drafts.csswg.org/css-values-4/#angles
export using Angle = TypedCalc<{.type = Some(NumericBaseType::ANGLE)}>;

// https://drafts.csswg.org/css-values-4/#frequency
export using Frequency = TypedCalc<{.type = Some(NumericBaseType::FREQUENCY)}>;

// https://drafts.csswg.org/css-values-4/#resolution
export using Resolution = TypedCalc<{.type = Some(NumericBaseType::RESOLUTION)}>;

// https://drafts.csswg.org/css-values-4/#percentages
export using Percentage = TypedCalc<{.type = Some(NumericBaseType::PERCENT)}>;

// https://drafts.csswg.org/css-grid-2/#typedef-flex
export using Flex = TypedCalc<{.type = Some(NumericBaseType::FLEX)}>;

// https://drafts.csswg.org/css-values-4/#mixed-percentages
export using LengthPercentage = TypedCalc<{.type = Some(NumericBaseType::LENGTH), .acceptsPercent = true}>;
export using FrequencyPercentage = TypedCalc<{.type = Some(NumericBaseType::FREQUENCY), .acceptsPercent = true}>;
export using AnglePercentage = TypedCalc<{.type = Some(NumericBaseType::ANGLE), .acceptsPercent = true}>;
export using TimePercentage = TypedCalc<{.type = Some(NumericBaseType::TIME), .acceptsPercent = true}>;

// https://drafts.csswg.org/css-color-5/#relative-syntax
export using ChannelNumber = TypedCalc<{.acceptsChannels = true}>;
export using ChannelPercentage = TypedCalc<{.type = Some(NumericBaseType::PERCENT), .acceptsChannels = true}>;
export using ChannelAngle = TypedCalc<{.type = Some(NumericBaseType::ANGLE), .acceptsChannels = true}>;

// MARK: Literal values --------------------------------------------------------

export Number number(f64 value) {
    return {UNCHECKED, UnitValue{value, UnitValue::Unit::NONE}};
}

export Percentage percent(f64 value) {
    return {UNCHECKED, UnitValue{value, UnitValue::Unit::PERCENT}};
}

export Length px(f64 value) {
    return {UNCHECKED, UnitValue{value, UnitValue::Unit::PX}};
}

export Angle deg(f64 value) {
    return {UNCHECKED, UnitValue{value, UnitValue::Unit::DEG}};
}

export Resolution dppx(f64 value) {
    return {UNCHECKED, UnitValue{value, UnitValue::Unit::DPPX}};
}

template <CalcSpec SPEC>
struct ValueParser<TypedCalc<SPEC>> {
    static Res<TypedCalc<SPEC>> parse(Cursor<Sst>& c) {
        if (c.ended())
            return Error::invalidData("unexpected end of input");

        auto numeric = parseValue<TypedUnitValue<{.type = SPEC.type, .acceptsPercent = SPEC.acceptsPercent}>>(c);
        if (numeric) {
            return Ok(TypedCalc<SPEC>{UNCHECKED, numeric.take().unitValue()});
        }

        if (c.peek() == Sst::FUNC) {
            auto save = c;
            auto res = _parseTypedMathFunction(c);

            if (not res)
                c = save;
            return res;
        }

        // https://drafts.csswg.org/css-color-5/#relative-syntax
        // The component keywords return a <number>
        if constexpr (SPEC.acceptsChannels and not SPEC.type) {
            if (auto channel = parseColorChannel(c))
                return Ok(TypedCalc<SPEC>{UNCHECKED, channel.take()});
        }

        return numeric.none();
    }

    // https://drafts.csswg.org/css-values-4/#calc-syntax
    static Res<TypedCalc<SPEC>> _parseTypedMathFunction(Cursor<Sst>& c) {
        auto calc = try$(parseMathFunction(c));

        auto type = determineType(calc, SPEC.acceptsPercent ? SPEC.type : NONE);
        if (not type)
            return Error::invalidData("calc() type error");

        if (!type->matches(SPEC.type, SPEC.acceptsPercent))
            return Error::invalidData("calc() does not produce the right type");

        if (not SPEC.acceptsChannels and containsColorChannel(calc))
            return Error::invalidData("calc() component keyword outside of a relative color");

        return Ok(TypedCalc<SPEC>{UNCHECKED, std::move(calc)});
    }
};

template <CalcSpec SPEC>
struct ValueSerializer<TypedCalc<SPEC>> {
    static Res<> serialize(Io::TextWriter& w, TypedCalc<SPEC> const& value) {
        Calc const& calc = value.calcTree();

        // https://drafts.csswg.org/css-color-5/#serial-relative-color
        if constexpr (SPEC.acceptsChannels) {
            if (auto [channel] = calc.is<ColorChannelNode>())
                return serializeValue(w, channel.name);
        }

        return serializeMathFunction(w, calc);
    }
};

} // namespace Vaev::Css

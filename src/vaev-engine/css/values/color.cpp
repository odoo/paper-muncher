module;

#include <karm/macros>

export module Vaev.Engine:css.values.color;

import Karm.Core;
import Karm.Gfx;
import Karm.Logger;

import :css.lexer;
import :css.parser;
import :css.values.base;
import :css.values.keywords;
import :css.values.numeric;
import :css.values.primitives;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Css {

// https://drafts.csswg.org/css-color-4/#typedef-color-space
export struct ColorSpace {
    enum struct _Type {
        POLAR,
        RECTANGULAR,

        _LEN0,
    };

    using enum _Type;

    // https://drafts.csswg.org/css-color-4/#typedef-rectangular-color-space
    enum struct _Rectangular {
        SRGB,
        SRGB_LINEAR,
        DISPLAY_P3,
        A98_RGB,
        PROPHOTO_RGB,
        REC2020,
        LAB,
        OKLAB,
        XYZ,
        XYZ_D50,
        XYZ_D65,

        _LEN1,

    };

    using enum _Rectangular;

    // https://drafts.csswg.org/css-color-4/#typedef-hue-interpolation-method
    enum struct _Interpolation {
        SHORTER,
        LONGER,
        INCREASING,
        DECREASING,

        _LEN2,
    };

    using enum _Interpolation;

    // https://drafts.csswg.org/css-color-4/#typedef-polar-color-space
    enum struct _Polar {
        HSL,
        HWB,
        LCH,
        OKLCH,

        _LEN3,
    };

    using enum _Polar;

    _Type type;

    union {
        _Rectangular rectangular;

        struct {
            _Polar polar;
            _Interpolation interpolation;
        };
    };

    constexpr ColorSpace(_Rectangular rectangular)
        : type(_Type::RECTANGULAR), rectangular(rectangular) {
    }

    constexpr ColorSpace(_Polar polar, _Interpolation interpolation)
        : type(_Type::POLAR), polar(polar), interpolation(interpolation) {
    }

    constexpr ColorSpace()
        : type(_Type::RECTANGULAR), rectangular(_Rectangular::SRGB) {
    }

    void repr(Io::Emit& e) const {
        if (type == ColorSpace::RECTANGULAR) {
            e("{}", rectangular);
        } else {
            e("{} {}", polar, interpolation);
        }
    }

    static ColorSpace fromStr(Str name) {
        if (name == "lch")
            return ColorSpace(HSL, SHORTER);

        return ColorSpace();
    }
};

// https://drafts.csswg.org/css-color-4/#typedef-system-color
export enum struct SystemColor : u8 {
#define COLOR(NAME, ...) NAME,
#include "defs/system-colors.inc"

#undef COLOR

    _LEN
};

// https://drafts.csswg.org/css-color-4/#hue-syntax
// <hue> = <number> | <angle>
export using Hue = Union<ChannelNumber, ChannelAngle>;

// https://drafts.csswg.org/css-color-4/#alpha-syntax
// <alpha-value> = <number> | <percentage>
export using AlphaValue = Union<ChannelNumber, ChannelPercentage>;

export using ColorComponent = Union<ChannelNumber, ChannelPercentage, Keywords::None>;
export using HueComponent = Meta::ListFlatten<Union<Hue, Keywords::None>>;
export using AlphaComponent = Meta::ListFlatten<Union<AlphaValue, Keywords::None>>;

export struct OriginColor;

// https://drafts.csswg.org/css-color-4/#specifying-oklab-oklch
export struct Oklch {
    Opt<Box<OriginColor>> origin;
    ColorComponent lightness;
    ColorComponent chroma;
    HueComponent hue;
    Opt<AlphaComponent> alpha;

    void repr(Io::Emit& e) const {
        e("(oklch {} {} {} {} {})", origin, lightness, chroma, hue, alpha);
    }
};

// https://drafts.csswg.org/css-color-4/#rgb-functions
export struct Rgb {
    Opt<Box<OriginColor>> origin;
    ColorComponent red;
    ColorComponent green;
    ColorComponent blue;
    Opt<AlphaComponent> alpha;

    void repr(Io::Emit& e) const {
        e("(rgb {} {} {} {} {})", origin, red, green, blue, alpha);
    }
};

// https://drafts.csswg.org/css-color-4/#color-function
export struct PredefinedColor {
    // <predefined-rgb> = srgb | srgb-linear | display-p3 | display-p3-linear | a98-rgb | prophoto-rgb | rec2020
    // <xyz-space> = xyz | xyz-d50 | xyz-d65
    enum struct Space {
        SRGB,
        SRGB_LINEAR,
        DISPLAY_P3,
        DISPLAY_P3_LINEAR,
        A98_RGB,
        PROPHOTO_RGB,
        REC2020,
        XYZ,
        XYZ_D50,
        XYZ_D65,

        _LEN,
    };

    Opt<Box<OriginColor>> origin;
    Space space;
    Array<ColorComponent, 3> components;
    Opt<AlphaComponent> alpha;

    void repr(Io::Emit& e) const {
        e("(color {} {} {} {})", origin, space, components, alpha);
    }
};

// https://drafts.csswg.org/css-color-4/#the-hsl-notation
export struct Hsl {
    Opt<Box<OriginColor>> origin;
    HueComponent hue;
    ColorComponent saturation;
    ColorComponent lightness;
    Opt<AlphaComponent> alpha;

    void repr(Io::Emit& e) const {
        e("(hsl {} {} {} {} {})", origin, hue, saturation, lightness, alpha);
    }
};

export struct ColorMix;

// https://drafts.csswg.org/css-color-4/#typedef-color
export using Color = Union<
    Gfx::Color,
    Rgb,
    Hsl,
    PredefinedColor,
    Oklch,
    Keywords::CurrentColor,
    SystemColor,
    Box<ColorMix>>;

// https://drafts.csswg.org/css-color-5/#relative-syntax
export struct OriginColor {
    Color color;

    void repr(Io::Emit& e) const {
        e("{}", color);
    }
};

// https://drafts.csswg.org/css-color-5/#funcdef-color-mix
export struct ColorMix {
    struct Side {
        Color color;
        // FIXME: Allow calc.
        Opt<LegacyPercentage> perc;

        void repr(Io::Emit& e) const {
            e("{}", color);
            if (perc)
                e(" {}", *perc);
        }
    };

    ColorSpace colorSpace;
    Side lhs;
    Side rhs;

    void repr(Io::Emit& e) const {
        e("(color-mix {} {} {})", colorSpace, lhs, rhs);
    }
};

// https://drafts.csswg.org/css-color-4/#typedef-named-color
#define COLOR(NAME, _, VALUE) \
    export constexpr Gfx::Color NAME = Gfx::Color::fromHex(VALUE);
#include "defs/colors.inc"
#undef COLOR

Opt<Color> parseNamedColor(Str name) {

#define COLOR(ID, NAME, ...)   \
    if (eqCi(name, #NAME ""s)) \
        return Some(ID);
#include "defs/colors.inc"

#undef COLOR

    return NONE;
}

Opt<SystemColor> parseSystemColor(Str name) {
#define COLOR(ID, NAME, ...)   \
    if (eqCi(name, #NAME ""s)) \
        return Some(SystemColor::ID);
#include "defs/system-colors.inc"

#undef COLOR

// https://drafts.csswg.org/css-color-4/#deprecated-system-colors
#define ALIAS(NAME, ID)        \
    if (eqCi(name, #NAME ""s)) \
        return Some(SystemColor::ID);
#include "defs/deprecated-system-colors.inc"

#undef ALIAS

    return NONE;
}

export template <>
struct ValueParser<Color> {
    static Res<Gfx::Color> _parseHexColor(Io::SScan& s) {
        if (s.next() != '#')
            panic("expected '#'");

        auto nextHex = [&](usize len) {
            return Io::atou(s.slice(len), {.base = 16}).unwrapOr(0);
        };

        if (s.rem() == 3) {
            // #RGB
            auto r = nextHex(1);
            auto g = nextHex(1);
            auto b = nextHex(1);
            return Ok(Gfx::Color::fromRgb(r | (r << 4), g | (g << 4), b | (b << 4)));
        } else if (s.rem() == 4) {
            // #RGBA
            auto r = nextHex(1);
            auto g = nextHex(1);
            auto b = nextHex(1);
            auto a = nextHex(1);
            return Ok(Gfx::Color::fromRgba(r | (r << 4), g | (g << 4), b | (b << 4), a | (a << 4)));
        } else if (s.rem() == 6) {
            // #RRGGBB
            auto r = nextHex(2);
            auto g = nextHex(2);
            auto b = nextHex(2);
            return Ok(Gfx::Color::fromRgb(r, g, b));
        } else if (s.rem() == 8) {
            // #RRGGBBAA
            auto r = nextHex(2);
            auto g = nextHex(2);
            auto b = nextHex(2);
            auto a = nextHex(2);
            return Ok(Gfx::Color::fromRgba(r, g, b, a));
        } else {
            return Error::invalidData("invalid color format");
        }
    }

    static Res<u8> _parseAlphaValue(Cursor<Sst>& scan) {
        if (scan.ended())
            return Error::invalidData("unexpected end of input");

        // FIXME: Allow calc.
        if (scan.peek() == Token::Type::PERCENTAGE) {
            auto perc = try$(parseValue<LegacyPercentage>(scan)).value();
            return Ok(Math::round((perc * 255) / 100));
        } else if (scan.peek() == Token::Type::NUMBER)
            return Ok(Math::round(try$(parseValue<f64>(scan)) * 255));
        return Error::invalidData("expected alpha channel");
    }

    static Res<Gfx::Color> _parseSRGBLegacyFuncColor(Sst const& s) {
        Cursor<Sst> scan = s.content;
        eatWhitespace(scan);

        if (scan.ended())
            return Error::invalidData("unexpected end of input");

        bool usingPercentages = scan.peek() == Token::Type::PERCENTAGE;

        Array<u8, 3> channels{};
        for (usize i = 0; i < 3; ++i) {
            if (scan.ended())
                return Error::invalidData("unexpected end of input");

            // FIXME: Allow calc.
            if (usingPercentages) {
                auto perc = try$(parseValue<LegacyPercentage>(scan));
                channels[i] = Math::round((perc.value() * 255) / 100.0f);
            } else {
                channels[i] = try$(parseValue<f64>(scan));
            }
            eatWhitespace(scan);
            if (i < 2) {
                if (not scan.skip(Token::COMMA))
                    return Error::invalidData("expected comma between rgb color channels");
                eatWhitespace(scan);
            }
        }

        u8 r = channels[0];
        u8 g = channels[1];
        u8 b = channels[2];

        eatWhitespace(scan);
        if (scan.ended())
            return Ok(Gfx::Color::fromRgb(r, g, b));

        if (not scan.skip(Token::COMMA))
            return Error::invalidData("expected comma before alpha channel");

        eatWhitespace(scan);
        return Ok(Gfx::Color::fromRgba(r, g, b, try$(_parseAlphaValue(scan))));
    }

    // https://drafts.csswg.org/css-color-4/#typedef-legacy-hsl-syntax
    static Res<Gfx::Color> _parseHSLLegacyFuncColor(Sst const& s) {
        Cursor<Sst> scan = s.content;
        eatWhitespace(scan);

        if (scan.ended())
            return Error::invalidData("unexpected end of input");

        // FIXME: Allow calc.
        f64 hue;
        if (scan.skip(Token::ident("none")))
            hue = 0;
        else if (scan.peek() == Token::DIMENSION)
            hue = try$(parseValue<LegacyAngle>(scan)).unitValue().to(UnitValue::Unit::DEG);
        else if (scan.peek() == Token::Type::NUMBER)
            hue = try$(parseValue<f64>(scan));
        else
            return Error::invalidData("expected hue");

        eatWhitespace(scan);

        if (not scan.skip(Token::COMMA))
            return Error::invalidData("comma is expected separating hsl components");
        eatWhitespace(scan);

        // FIXME: Allow calc.
        auto sat = try$(parseValue<LegacyPercentage>(scan)).value() / 100.0f;
        eatWhitespace(scan);

        if (not scan.skip(Token::COMMA))
            return Error::invalidData("comma is expected separating hsl components");
        eatWhitespace(scan);

        // FIXME: Allow calc.
        auto l = try$(parseValue<LegacyPercentage>(scan)).value() / 100.0f;
        eatWhitespace(scan);

        if (scan.ended()) {
            auto color = Gfx::hslToRgb(Gfx::Hsl{hue, sat, l});
            return Ok(color);
        }

        if (not scan.skip(Token::COMMA))
            return Error::invalidData("expected comma before alpha channel");

        eatWhitespace(scan);
        auto alpha = try$(_parseAlphaValue(scan));
        auto color = Gfx::hslToRgb(Gfx::Hsl{hue, sat, l});
        return Ok(color.withAlpha(alpha));
    }

    static Res<Opt<Box<OriginColor>>> _parseOriginColor(Cursor<Sst>& scan) {
        eatWhitespace(scan);
        if (not scan.skip(Token::ident("from")))
            return Ok(NONE);

        eatWhitespace(scan);
        return Ok(Some(makeBox<OriginColor>(try$(parseValue<Color>(scan)))));
    }

    static Res<Opt<AlphaComponent>> _parseAlphaComponent(Cursor<Sst>& scan) {
        eatWhitespace(scan);
        if (not scan.skip(Token::delim("/")))
            return Ok(NONE);

        eatWhitespace(scan);
        return Ok(Some(try$(parseValue<AlphaComponent>(scan))));
    }

    // https://drafts.csswg.org/css-color-4/#predefined
    static Opt<PredefinedColor::Space> _parsePredefinedColorSpace(Cursor<Sst>& scan) {
        if (scan.skip(Token::ident("srgb")))
            return Some(PredefinedColor::Space::SRGB);
        if (scan.skip(Token::ident("srgb-linear")))
            return Some(PredefinedColor::Space::SRGB_LINEAR);
        if (scan.skip(Token::ident("display-p3")))
            return Some(PredefinedColor::Space::DISPLAY_P3);
        if (scan.skip(Token::ident("display-p3-linear")))
            return Some(PredefinedColor::Space::DISPLAY_P3_LINEAR);
        if (scan.skip(Token::ident("a98-rgb")))
            return Some(PredefinedColor::Space::A98_RGB);
        if (scan.skip(Token::ident("prophoto-rgb")))
            return Some(PredefinedColor::Space::PROPHOTO_RGB);
        if (scan.skip(Token::ident("rec2020")))
            return Some(PredefinedColor::Space::REC2020);
        if (scan.skip(Token::ident("xyz")))
            return Some(PredefinedColor::Space::XYZ);
        if (scan.skip(Token::ident("xyz-d50")))
            return Some(PredefinedColor::Space::XYZ_D50);
        if (scan.skip(Token::ident("xyz-d65")))
            return Some(PredefinedColor::Space::XYZ_D65);
        return NONE;
    }

    // https://drafts.csswg.org/css-color-5/#color-function
    // color() = color( [from <color>]? <colorspace-params> [ / [ <alpha-value> | none ] ]? )
    // <colorspace-params> = [<custom-params> | <predefined-rgb-params> | <xyz-params>]
    // <predefined-rgb-params> = <predefined-rgb> [ <number> | <percentage> | none ]{3}
    // <xyz-params> = <xyz-space> [ <number> | <percentage> | none ]{3}
    static Res<PredefinedColor> _parseColorFunc(Sst const& s) {
        Cursor<Sst> scan = s.content;

        auto origin = try$(_parseOriginColor(scan));

        eatWhitespace(scan);
        auto space = _parsePredefinedColorSpace(scan);
        if (not space)
            return Error::invalidData("expected predefined color space");

        eatWhitespace(scan);
        auto first = try$(parseValue<ColorComponent>(scan));

        eatWhitespace(scan);
        auto second = try$(parseValue<ColorComponent>(scan));

        eatWhitespace(scan);
        auto third = try$(parseValue<ColorComponent>(scan));

        auto alpha = try$(_parseAlphaComponent(scan));

        eatWhitespace(scan);
        if (not scan.ended())
            return Error::invalidData("unexpected tokens at the end of color()");

        return Ok(PredefinedColor{std::move(origin), *space, {first, second, third}, alpha});
    }

    static Res<Gfx::Color> _parseLegacyFuncColor(Sst const& s) {
        if (s.prefix == Token::function("rgb(") or s.prefix == Token::function("rgba(")) {
            return _parseSRGBLegacyFuncColor(s);
        } else if (s.prefix == Token::function("hsl(") or s.prefix == Token::function("hsla(")) {
            return _parseHSLLegacyFuncColor(s);
        } else {
            return Error::invalidData("unknown color function");
        }
    }

    static Res<ColorMix::Side> _parseColorMixSide(Cursor<Sst>& s) {
        // FIXME: Allow calc.
        Opt<LegacyPercentage> percent;

        if (s.ended())
            return Error::invalidData("unexpected end of input");

        if (s.peek() == Token::Type::PERCENTAGE) {
            percent = Some(try$(parseValue<LegacyPercentage>(s)));
            eatWhitespace(s);
            return Ok(ColorMix::Side{
                try$(parseValue<Color>(s)),
                percent,
            });
        }

        Color color = try$(parseValue<Color>(s));
        eatWhitespace(s);
        if (not s.ended() and s.peek() == Token::Type::PERCENTAGE)
            percent = Some(try$(parseValue<LegacyPercentage>(s)));

        return Ok(ColorMix::Side{
            std::move(color),
            percent,
        });
    }

    // https://drafts.csswg.org/css-color-5/#relative-RGB
    // <modern-rgb-syntax> = rgb( [ from <color> ]?
    //         [ <number> | <percentage> | none]{3}
    //         [ / [<alpha-value> | none] ]?  )
    static Res<Rgb> _parseRgbFunc(Sst const& s) {
        Cursor<Sst> scan = s.content;

        auto origin = try$(_parseOriginColor(scan));

        eatWhitespace(scan);
        auto red = try$(parseValue<ColorComponent>(scan));

        eatWhitespace(scan);
        auto green = try$(parseValue<ColorComponent>(scan));

        eatWhitespace(scan);
        auto blue = try$(parseValue<ColorComponent>(scan));

        auto alpha = try$(_parseAlphaComponent(scan));

        eatWhitespace(scan);
        if (not scan.ended())
            return Error::invalidData("unexpected tokens at the end of rgb()");

        return Ok(Rgb{std::move(origin), red, green, blue, alpha});
    }

    // https://drafts.csswg.org/css-color-5/#relative-HSL
    // <modern-hsl-syntax> = hsl([from <color>]?
    //           [<hue> | none]
    //           [<percentage> | <number> | none]
    //           [<percentage> | <number> | none]
    //           [ / [<alpha-value> | none] ]? )
    static Res<Hsl> _parseHslFunc(Sst const& s) {
        Cursor<Sst> scan = s.content;

        auto origin = try$(_parseOriginColor(scan));

        eatWhitespace(scan);
        auto hue = try$(parseValue<HueComponent>(scan));

        eatWhitespace(scan);
        auto saturation = try$(parseValue<ColorComponent>(scan));

        eatWhitespace(scan);
        auto lightness = try$(parseValue<ColorComponent>(scan));

        auto alpha = try$(_parseAlphaComponent(scan));

        eatWhitespace(scan);
        if (not scan.ended())
            return Error::invalidData("unexpected tokens at the end of hsl()");

        return Ok(Hsl{std::move(origin), hue, saturation, lightness, alpha});
    }

    // https://drafts.csswg.org/css-color-5/#relative-OkLCh
    // oklch() = oklch([from <color>]?
    //           [<percentage> | <number> | none]
    //           [<percentage> | <number> | none]
    //           [<hue> | none]
    //           [ / [<alpha-value> | none] ]? )
    static Res<Oklch> _parseOklchFunc(Sst const& s) {
        Cursor<Sst> scan = s.content;

        auto origin = try$(_parseOriginColor(scan));

        eatWhitespace(scan);
        auto lightness = try$(parseValue<ColorComponent>(scan));

        eatWhitespace(scan);
        auto chroma = try$(parseValue<ColorComponent>(scan));

        eatWhitespace(scan);
        auto hue = try$(parseValue<HueComponent>(scan));

        auto alpha = try$(_parseAlphaComponent(scan));

        eatWhitespace(scan);
        if (not scan.ended())
            return Error::invalidData("unexpected tokens at the end of oklch()");

        return Ok(Oklch{std::move(origin), lightness, chroma, hue, alpha});
    }

    // https://drafts.csswg.org/css-color-5/#funcdef-color-mix
    static Res<Color> _parseColorMixFunc(Sst const& s) {
        Cursor<Sst> scan = s.content;

        eatWhitespace(scan);
        if (not scan.skip(Token::ident("in"))) // FIXME: correct token class?
            return Error::invalidData("expected 'in' keyword");

        eatWhitespace(scan);
        if (scan.ended() or not(scan.peek() == Token::IDENT))
            return Error::invalidData("expected color-space identifier");

        // FIXME: not parsing interpolation method for polar spaces
        auto colorSpace = scan.next().token.data;
        if (not skipOmmitableComma(scan))
            return Error::invalidData("expected comma separting color mix arguments");

        auto lhs = try$(_parseColorMixSide(scan));
        if (not skipOmmitableComma(scan))
            return Error::invalidData("expected comma");

        auto rhs = try$(_parseColorMixSide(scan));
        return Ok(makeBox<ColorMix>(ColorSpace::fromStr(colorSpace), std::move(lhs), std::move(rhs)));
    }

    static Res<Color> parse(Cursor<Sst>& c) {
        if (c.ended())
            return Error::invalidData("unexpected end of input");

        if (c.peek() == Token::HASH) {
            Io::SScan scan = c->token.data.str();
            c.next();
            return Ok(try$(_parseHexColor(scan)));
        } else if (c.peek() == Token::IDENT) {
            Str data = c->token.data.str();

            if (eqCi(data, "currentcolor"s)) {
                c.next();
                return Ok(Keywords::CURRENT_COLOR);
            }

            if (eqCi(data, "transparent"s)) {
                c.next();
                return Ok(Gfx::ALPHA);
            }

            auto maybeColor = parseNamedColor(data);
            if (maybeColor) {
                c.next();
                return Ok(maybeColor.expect());
            }

            auto maybeSystemColor = parseSystemColor(data);
            if (maybeSystemColor) {
                c.next();
                return Ok(maybeSystemColor.expect());
            }

        } else if (c.peek() == Sst::FUNC) {

            if (c->prefix == Token::function("color-mix(")) {
                auto color = try$(_parseColorMixFunc(*c));
                c.next();
                return Ok(color);
            }

            if (c->prefix == Token::function("rgb(") or c->prefix == Token::function("rgba(")) {
                if (auto color = _parseRgbFunc(*c)) {
                    c.next();
                    return Ok(color.take());
                }
            }

            if (c->prefix == Token::function("hsl(") or c->prefix == Token::function("hsla(")) {
                if (auto color = _parseHslFunc(*c)) {
                    c.next();
                    return Ok(color.take());
                }
            }

            if (c->prefix == Token::function("color(")) {
                auto color = try$(_parseColorFunc(*c));
                c.next();
                return Ok(color);
            }

            if (c->prefix == Token::function("oklch(")) {
                auto color = try$(_parseOklchFunc(*c));
                c.next();
                return Ok(color);
            }

            auto color = try$(_parseLegacyFuncColor(*c));
            c.next();
            return Ok(color);
        }

        return Error::invalidData("expected color");
    }
};

export template <>
struct ValueSerializer<Color> {
    // https://drafts.csswg.org/css-color-5/#serial-relative-color
    static Res<> _serializeOriginColor(Io::TextWriter& w, Opt<Box<OriginColor>> const& origin) {
        if (not origin)
            return Ok();

        try$(w.writeStr("from "s));
        try$(serialize(w, (*origin)->color));
        return w.writeStr(" "s);
    }

    // https://drafts.csswg.org/css-color-4/#serializing-color-values
    static Res<> serialize(Io::TextWriter& w, Color const& value) {
        // FIXME: This is a rough approximate of the spec and only supports srgb.

        return value.visit(
            [&](Gfx::Color const& srgb) -> Res<> {
                if (srgb.alpha == Limits<u8>::MAX) {
                    try$(w.writeStr("rgb("s));
                } else {
                    try$(w.writeStr("rgba("s));
                }

                try$(serializeValue(w, static_cast<Integer>(srgb.red)));
                try$(w.writeStr(", "s));
                try$(serializeValue(w, static_cast<Integer>(srgb.green)));
                try$(w.writeStr(", "s));
                try$(serializeValue(w, static_cast<Integer>(srgb.blue)));

                if (srgb.alpha < Limits<u8>::MAX) {
                    try$(w.writeStr(", "s));
                    try$(serializeValue(w, static_cast<f64>(srgb.alpha) / 255.0));
                }

                try$(w.writeStr(")"s));

                return Ok();
            },
            // https://drafts.csswg.org/css-color-4/#serializing-sRGB-values
            [&](Rgb const& rgb) -> Res<> {
                try$(w.writeStr("rgb("s));
                try$(_serializeOriginColor(w, rgb.origin));
                try$(serializeValue(w, rgb.red));
                try$(w.writeStr(" "s));
                try$(serializeValue(w, rgb.green));
                try$(w.writeStr(" "s));
                try$(serializeValue(w, rgb.blue));

                if (rgb.alpha) {
                    try$(w.writeStr(" / "s));
                    try$(serializeValue(w, *rgb.alpha));
                }

                return w.writeStr(")"s);
            },
            // https://drafts.csswg.org/css-color-4/#serializing-sRGB-values
            [&](Hsl const& hsl) -> Res<> {
                try$(w.writeStr("hsl("s));
                try$(_serializeOriginColor(w, hsl.origin));
                try$(serializeValue(w, hsl.hue));
                try$(w.writeStr(" "s));
                try$(serializeValue(w, hsl.saturation));
                try$(w.writeStr(" "s));
                try$(serializeValue(w, hsl.lightness));

                if (hsl.alpha) {
                    try$(w.writeStr(" / "s));
                    try$(serializeValue(w, *hsl.alpha));
                }

                return w.writeStr(")"s);
            },
            // https://drafts.csswg.org/css-color-4/#serializing-color-function-values
            [&](PredefinedColor const& color) -> Res<> {
                try$(w.writeStr("color("s));
                try$(_serializeOriginColor(w, color.origin));
                try$(serializeValue(w, color.space));

                for (auto const& component : color.components) {
                    try$(w.writeStr(" "s));
                    try$(serializeValue(w, component));
                }

                if (color.alpha) {
                    try$(w.writeStr(" / "s));
                    try$(serializeValue(w, *color.alpha));
                }

                return w.writeStr(")"s);
            },
            // https://drafts.csswg.org/css-color-4/#serializing-oklab-oklch
            [&](Oklch const& oklch) -> Res<> {
                try$(w.writeStr("oklch("s));
                try$(_serializeOriginColor(w, oklch.origin));
                try$(serializeValue(w, oklch.lightness));
                try$(w.writeStr(" "s));
                try$(serializeValue(w, oklch.chroma));
                try$(w.writeStr(" "s));
                try$(serializeValue(w, oklch.hue));

                // the string " / " (an ASCII space, then forward slash, then another space) must be used to separate
                // the final color component (b, or C) value from the alpha value.
                if (oklch.alpha) {
                    try$(w.writeStr(" / "s));
                    try$(serializeValue(w, *oklch.alpha));
                }

                return w.writeStr(")"s);
            },
            [&](auto const& other) -> Res<> {
                return Io::format(w, "{}", other);
            }
        );
    }
};

// https://drafts.csswg.org/css-color-4/#typedef-opacity-opacity-value
// <opacity-value> = <number> | <percentage>
export using OpacityValue = Union<Number, Percentage>;

export template <>
struct ValueParser<OpacityValue> {
    static Res<OpacityValue> parse(Cursor<Sst>& c) {
        if (c.ended())
            return Error::invalidData("unexpected end of input");

        // NOTE: A literal <percentage> is equivalent to the <number> it maps to,
        //       only math functions keep their percentages.
        if (c.peek() == Token::PERCENTAGE) {
            auto percentage = try$(parseValue<LegacyPercentage>(c));
            return Ok(number(percentage.value() / 100.));
        }

        if (auto n = parseValue<Number>(c))
            return Ok(n.take());
        return Ok(try$(parseValue<Percentage>(c)));
    }
};

} // namespace Vaev::Css

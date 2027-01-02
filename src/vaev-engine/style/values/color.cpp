export module Vaev.Engine:style.values.color;

import Karm.Core;
import Karm.Gfx;
import Karm.Logger;

import :css.values.calc;
import :css.values.color;
import :css.values.numeric;
import :style.values.base;
import :style.values.keywords;
import :style.values.numeric;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// MARK: Color Interpolation ---------------------------------------------------

template <typename Polar>
static void _preparePolar(Css::ColorSpace const& space, Polar& a, Polar& b) {
    auto delta = b.hue - a.hue;
    if (space.interpolation == Css::ColorSpace::SHORTER) {
        if (delta > 180.f)
            a.hue += 360.0f;
        else if (delta < -180.f)
            b.hue += 360.0f;
    } else if (space.interpolation == Css::ColorSpace::LONGER) {
        if (0.0f < delta and delta < 180.0f)
            a.hue += 360.0f;
        else if (-180.0f < delta and delta <= 0.0f)
            b.hue += 360.0f;
    } else if (space.interpolation == Css::ColorSpace::INCREASING) {
        if (delta < 0.0f)
            b.hue += 360.0f;
    } else {
        if (delta > 0.0f)
            a.hue += 360.0f;
    }
}

template <typename Polar>
static Polar _interpolatePolar(Css::ColorSpace const& space, Polar a, Polar b, f64 t) {
    _preparePolar(space, a, b);
    return a.lerpWith(b, t);
}

// https://drafts.csswg.org/css-color-4/#interpolation
// NOSPEC: Not compliant regarding missing or carried values
export Gfx::Color interpolate(Css::ColorSpace const& space, Gfx::Color a, Gfx::Color b, f64 t) {
    a = a.premultiply();
    b = b.premultiply();

    if (space.type == Css::ColorSpace::RECTANGULAR) {
        switch (space.rectangular) {
        case Css::ColorSpace::SRGB:
            return a.lerpWith(b, t).unpremultiply();

        default:
            logWarn("interpolation method is not supported: {}", space.rectangular);
            return Gfx::FUCHSIA;
        }
    } else if (space.type == Css::ColorSpace::POLAR) {
        switch (space.polar) {
        case Css::ColorSpace::HSL:
            return Gfx::hslToRgb(
                       _interpolatePolar<Gfx::Hsl>(
                           space,
                           Gfx::rgbToHsl(a),
                           Gfx::rgbToHsl(b),
                           t
                       )
            )
                .unpremultiply();

        default:
            logWarn("interpolation method is not supported: {}", space.polar);
            return Gfx::FUCHSIA;
        }
    }

    return Gfx::WHITE;
}

// https://drafts.csswg.org/css-color-4/#css-system-colors
constexpr Array _SYSTEM_COLORS = {
#define COLOR(NAME, _, VALUE) Gfx::Color::fromHex(VALUE),
#include "../../css/values/defs/system-colors.inc"

#undef COLOR
};

// MARK: Gamut Mapping ---------------------------------------------------------

// https://drafts.csswg.org/css-color-4/#pseudo-binsearch
// To Binary Search Gamut Map with Local MINDE a color origin in color space origin color space to be in gamut of a
// destination color space destination:
static Gfx::Srgb _gamutMapToSrgb(Gfx::Oklch originOklch) {
    // NOTE: The destination is sRGB, which has gamut limits, so step 1 does not apply. The origin is already in OkLCh,
    // so step 2 does not apply either.

    // 3. if the Lightness of origin_OkLCh is greater than or equal to 100%, convert `oklab(1 0 0 / origin.alpha)`
    // to destination and return it as the gamut mapped color
    if (originOklch.l >= 1)
        return Gfx::oklabToSrgb({1, 0, 0});

    // 4. if the Lightness of origin_OkLCh is less than or equal to 0%, convert `oklab(0 0 0 / origin.alpha)` to
    // destination and return it as the gamut mapped color
    if (originOklch.l <= 0)
        return Gfx::oklabToSrgb({0, 0, 0});

    // 5. let inGamut(color) be a function which returns true if, when passed a color, that color is inside the
    // gamut of destination. For HSL and HWB, it returns true if the color is inside the gamut of sRGB.
    auto inGamut = [](Gfx::Oklch color) {
        auto srgb = Gfx::oklchToSrgb(color);
        return srgb.r >= 0 and srgb.r <= 1 and
               srgb.g >= 0 and srgb.g <= 1 and
               srgb.b >= 0 and srgb.b <= 1;
    };

    // 6. if inGamut(origin_OkLCh) is true, convert origin_OkLCh to destination and return it as the gamut mapped
    // color
    if (inGamut(originOklch))
        return Gfx::oklchToSrgb(originOklch);

    // 7. otherwise, let delta(one, two) be a function which returns the deltaEOK of color one compared to color two
    auto delta = [](Gfx::Srgb one, Gfx::Oklch two) {
        return Gfx::deltaEOk(Gfx::srgbToOklab(one), Gfx::oklchToOklab(two));
    };

    // 8. let JND be 0.02
    f64 jnd = 0.02;

    // 9. let epsilon be 0.0001
    f64 epsilon = 0.0001;

    // 10. let clip(color) be a function which converts color to destination, clamps each component to the bounds of
    // the reference range for that component and returns the result
    auto clip = [](Gfx::Oklch color) -> Gfx::Srgb {
        auto srgb = Gfx::oklchToSrgb(color);
        return {clamp01(srgb.r), clamp01(srgb.g), clamp01(srgb.b)};
    };

    // 11. set current to origin_OkLCh
    auto current = originOklch;

    // 12. set clipped to clip(current)
    auto clipped = clip(current);

    // 13. set E to delta(clipped, current)
    f64 e = delta(clipped, current);

    // 14. if E < JND
    // 14.1. return clipped as the gamut mapped color
    if (e < jnd)
        return clipped;

    // 15. set min to zero
    f64 min = 0;

    // 16. set max to the OkLCh chroma of origin_OkLCh
    f64 max = originOklch.c;

    // 17. let min_inGamut be a boolean that represents when min is still in gamut, and set it to true
    bool minInGamut = true;

    // 18. while (max - min is greater than epsilon) repeat the following steps
    while (max - min > epsilon) {
        // 18.1. set chroma to (min + max) /2
        f64 chroma = (min + max) / 2;

        // 18.2. set the chroma component of current to chroma
        current.c = chroma;

        // 18.3. if min_inGamut is true and also if inGamut(current) is true, set min to chroma and continue to
        // repeat these steps
        if (minInGamut and inGamut(current)) {
            min = chroma;
            continue;
        }

        // 18.4. otherwise, carry out these steps:
        // 18.4.1. set clipped to clip(current)
        clipped = clip(current);

        // 18.4.2. set E to delta(clipped, current)
        e = delta(clipped, current);

        // 18.4.3. if E < JND
        if (e < jnd) {
            // 18.4.3.1. if (JND - E < epsilon) return clipped as the gamut mapped color
            if (jnd - e < epsilon)
                return clipped;

            // 18.4.3.2. otherwise,
            // 18.4.3.2.1. set min_inGamut to false
            minInGamut = false;
            // 18.4.3.2.2. set min to chroma
            min = chroma;
        } else {
            // 18.4.4. otherwise, set max to chroma and continue to repeat these steps
            max = chroma;
        }
    }

    // 19. return clipped as the gamut mapped color
    return clipped;
}

// MARK: Color -----------------------------------------------------------------
// https://drafts.csswg.org/css-color-4/#resolving-color-values

// https://drafts.csswg.org/css-color-4/#typedef-color
export using Color = Union<Gfx::Color, Keywords::CurrentColor>;

Gfx::Color _mix(Css::ColorMix const& cm, Gfx::Color currentColor);

export Gfx::Color toUsed(Css::Color const& value, Gfx::Color currentColor);

// https://drafts.csswg.org/css-color-5/#rcs-intro
// NOSPEC: Colors compute to 8-bit sRGB, so missing and out of gamut values are lost.
struct ColorChannels {
    Array<f64, enumLen<Css::ColorChannelNode::Name>()> _values{};

    f64& operator[](Css::ColorChannelNode::Name name) {
        return _values[toUnderlyingType(name)];
    }

    f64 channel(Css::ColorChannelNode::Name name) const {
        return _values[toUnderlyingType(name)];
    }
};

static ColorChannels _originChannels(Opt<Box<Css::OriginColor>> const& origin, Gfx::Color currentColor, auto fill) {
    using enum Css::ColorChannelNode::Name;

    ColorChannels channels;
    if (not origin) {
        // https://drafts.csswg.org/css-color-4/#alpha-syntax
        // Unless otherwise specified, an <alpha-value> component of a color defaults to 100% when omitted.
        channels[ALPHA] = 1;
        return channels;
    }

    auto color = toUsed((*origin)->color, currentColor);
    fill(channels, color);

    // https://drafts.csswg.org/css-color-5/#relative-RGB
    // alpha is a <number> that corresponds to the origin color’s alpha transparency. 1.0 is equivalent to 100%.
    channels[ALPHA] = color.alpha / 255.0;
    return channels;
}

// NOSPEC: Color components are clamped at computed-value time instead of parsed-value time, so the declared value is
// kept as written.
static f64 _computeComponent(auto const& value, f64 percentBasis, ColorChannels const& channels) {
    // https://drafts.csswg.org/css-color-4/#missing
    // For all other purposes, a missing component behaves as a zero value, in the appropriate unit for that component: 0,
    // 0%, or 0deg.
    return value.visit(
        [](Keywords::None) -> f64 {
            return 0;
        },
        [&](Css::ChannelPercentage const& percentage) -> f64 {
            return computeValue(percentage, channels, percentBasis);
        },
        [&](Css::ChannelNumber const& number) -> f64 {
            return computeValue(number, channels);
        }
    );
}

// https://drafts.csswg.org/css-color-4/#hue-syntax
static Opt<f64> _computeHue(auto const& hue, ColorChannels const& channels) {
    auto degrees = hue.visit(
        [](Keywords::None) -> Opt<f64> {
            return NONE;
        },
        [&](Css::ChannelAngle const& angle) -> Opt<f64> {
            return Some(computeValue(angle, channels).value());
        },
        [&](Css::ChannelNumber const& number) -> Opt<f64> {
            return Some(computeValue(number, channels));
        }
    );

    // In hsl(calc(-infinity) 0 0) or hsl(calc(infinity) 0 0), the <hue> component is again normalized to 0 degrees.
    if (degrees and Math::isInf(*degrees))
        return Some(0.0);

    return degrees;
}

// https://drafts.csswg.org/css-color-4/#alpha-syntax
static f64 _computeAlpha(auto const& alpha, ColorChannels const& channels) {
    // https://drafts.csswg.org/css-color-5/#rcs-intro
    // If the alpha value of the relative color is omitted, it defaults to that of the origin color (rather than
    // defaulting to 100%, as it does in the absolute syntax).
    if (not alpha)
        return channels.channel(Css::ColorChannelNode::Name::ALPHA);

    // https://drafts.csswg.org/css-color-4/#alpha-syntax
    // Values outside the range [0,1] are not invalid, but are clamped to that range at parsed-value time.
    return clamp01(_computeComponent(*alpha, 1, channels));
}

// https://drafts.csswg.org/css-color-4/#rgb-functions
static Gfx::Color _computeRgb(Css::Rgb const& rgb, Gfx::Color currentColor) {
    using enum Css::ColorChannelNode::Name;

    auto channels = _originChannels(rgb.origin, currentColor, [](ColorChannels& channels, Gfx::Color origin) {
        // https://drafts.csswg.org/css-color-5/#relative-RGB
        // r, g, and b are all <number>s that correspond to the origin color’s red, green, and blue components after
        // conversion, if required to sRGB. 255.0 is equivalent to 100%.
        channels[R] = origin.red;
        channels[G] = origin.green;
        channels[B] = origin.blue;
    });

    // https://drafts.csswg.org/css-color-4/#rgb-functions
    // For r, g and b: 0% = 0.0, 100% = 255.0
    // Values outside these ranges are not invalid, but are clamped to the ranges defined here at parsed-value time.
    auto channel = [&](Css::ColorComponent const& component) -> u8 {
        return Math::round(clamp(_computeComponent(component, 255, channels), 0.0, 255.0));
    };

    return Gfx::Color::fromRgba(
        channel(rgb.red),
        channel(rgb.green),
        channel(rgb.blue),
        Math::round(_computeAlpha(rgb.alpha, channels) * 255)
    );
}

// https://drafts.csswg.org/css-color-4/#color-function
static Gfx::Color _computePredefinedColor(Css::PredefinedColor const& color, Gfx::Color currentColor) {
    using enum Css::ColorChannelNode::Name;

    // FIXME: Every predefined color space is treated as sRGB, and out of gamut colors are clamped instead of being gamut
    //        mapped.
    auto channels = _originChannels(color.origin, currentColor, [](ColorChannels& channels, Gfx::Color origin) {
        // https://drafts.csswg.org/css-color-5/#relative-color-function
        // r, g, and b are all <number>s that correspond to the origin color’s red, green, and blue components after
        // conversion, if required to the predefined RGB color space. The value 1.0 corresponds to 100%.
        // x, y, z are all <number>s that correspond to the origin color’s X, Y and Z components after conversion, if
        // required to relative CIE XYZ color space adapted to the relevant white point. The value 1.0 corresponds to
        // 100%.
        channels[R] = channels[X] = origin.red / 255.0;
        channels[G] = channels[Y] = origin.green / 255.0;
        channels[B] = channels[Z] = origin.blue / 255.0;
    });

    auto channel = [&](Css::ColorComponent const& component) -> u8 {
        return Math::round(clamp01(_computeComponent(component, 1, channels)) * 255);
    };

    return Gfx::Color::fromRgba(
        channel(color.components[0]),
        channel(color.components[1]),
        channel(color.components[2]),
        Math::round(_computeAlpha(color.alpha, channels) * 255)
    );
}

// https://drafts.csswg.org/css-color-4/#the-hsl-notation
static Gfx::Color _computeHsl(Css::Hsl const& hsl, Gfx::Color currentColor) {
    using enum Css::ColorChannelNode::Name;

    auto channels = _originChannels(hsl.origin, currentColor, [](ColorChannels& channels, Gfx::Color origin) {
        auto originHsl = Gfx::rgbToHsl(origin);

        // https://drafts.csswg.org/css-color-5/#relative-HSL
        // h is a <number> that corresponds to the origin color’s HSL hue, in degrees, after conversion, if required to
        // sRGB, normalized to a [0, 360] range. 90 is equivalent to 90deg.
        channels[H] = originHsl.hue;

        // s and l are <number>s that correspond to the origin color’s HSL saturation and lightness, after conversion, if
        // required to sRGB. 100 is equivalent to 100%.
        channels[S] = originHsl.saturation * 100;
        channels[L] = originHsl.lightness * 100;
    });

    // https://drafts.csswg.org/css-color-4/#missing
    // For all other purposes, a missing component behaves as a zero value, in the appropriate unit for that component: 0,
    // 0%, or 0deg.
    f64 hue = _computeHue(hsl.hue, channels).unwrapOr(0);

    // https://drafts.csswg.org/css-color-4/#the-hsl-notation
    // for S and L: 0% = 0.0, 100% = 100.0
    // For historical reasons, if the saturation is less than 0% it is clamped to 0% at parsed-value time, before being
    // converted to an sRGB color.
    f64 saturation = max(_computeComponent(hsl.saturation, 100, channels), 0.0);
    f64 lightness = _computeComponent(hsl.lightness, 100, channels);

    auto srgb = Gfx::hslToRgb({hue, saturation / 100, lightness / 100});
    return srgb.withAlpha(Math::round(_computeAlpha(hsl.alpha, channels) * 255));
}

// https://drafts.csswg.org/css-color-4/#css-gamut-mapping
static Gfx::Color _computeOklch(Css::Oklch const& oklch, Gfx::Color currentColor) {
    using enum Css::ColorChannelNode::Name;

    auto channels = _originChannels(oklch.origin, currentColor, [](ColorChannels& channels, Gfx::Color origin) {
        auto originOklch = Gfx::srgbToOklch({origin.red / 255.0, origin.green / 255.0, origin.blue / 255.0});

        // https://drafts.csswg.org/css-color-5/#relative-OkLCh
        // l is a <number> that corresponds to the origin color’s Oklab Lightness after conversion, if required, to
        // OkLCh. 1.0 is equivalent to 100%.
        channels[L] = originOklch.l;

        // c is a <number> that corresponds to the origin color’s OkLCh chroma after conversion, if required, to OkLCh.
        // 0.4 is equivalent to 100%.
        channels[C] = originOklch.c;

        // h is a <number> that corresponds to the origin color’s OkLCh hue, in degrees, after conversion, if required,
        // to OkLCh, normalized to a [0, 360] range. 90 is equivalent to 90deg.
        channels[H] = originOklch.h.unwrapOr(0);
    });

    // https://drafts.csswg.org/css-color-4/#specifying-oklab-oklch
    // for L: 0% = 0.0, 100% = 1.0
    // Values less than 0% or 0.0 must be clamped to 0% at parsed-value time; values greater than 100% or 1.0 are
    // clamped to 100% at parsed-value time.
    f64 lightness = clamp01(_computeComponent(oklch.lightness, 1, channels));

    // https://drafts.csswg.org/css-color-4/#specifying-oklab-oklch
    // for C: 0% = 0.0 100% = 0.4
    // If the provided value is negative, it is clamped to 0 at parsed-value time.
    f64 chroma = max(_computeComponent(oklch.chroma, 0.4, channels), 0.0);

    auto srgb = _gamutMapToSrgb({lightness, chroma, _computeHue(oklch.hue, channels)});

    return Gfx::Color::fromRgba(
        Math::round(srgb.r * 255),
        Math::round(srgb.g * 255),
        Math::round(srgb.b * 255),
        Math::round(_computeAlpha(oklch.alpha, channels) * 255)
    );
}

export template <>
struct ValueComputer<Css::Color> {
    static Color compute(Css::Color const& value, Gfx::Color currentColor) {
        return value.visit(
            [](Gfx::Color const& srgb) -> Color {
                return srgb;
            },
            // https://drafts.csswg.org/css-color-5/#resolving-rcs
            // FIXME: currentcolor is resolved eagerly, so children inherit the resolved color.
            [&](Css::Rgb const& rgb) -> Color {
                return _computeRgb(rgb, currentColor);
            },
            [&](Css::Hsl const& hsl) -> Color {
                return _computeHsl(hsl, currentColor);
            },
            [&](Css::PredefinedColor const& color) -> Color {
                return _computePredefinedColor(color, currentColor);
            },
            [&](Css::Oklch const& oklch) -> Color {
                return _computeOklch(oklch, currentColor);
            },
            // https://drafts.csswg.org/css-color-4/#resolving-other-colors
            // The currentcolor keyword computes to itself.
            [](Keywords::CurrentColor) -> Color {
                return Keywords::CURRENT_COLOR;
            },
            // For system colors, the computed and used value is the corresponding color in its color space.
            [](Css::SystemColor const& system) -> Color {
                return _SYSTEM_COLORS[static_cast<usize>(system)];
            },
            // https://drafts.csswg.org/css-color-5/#resolving-mix
            // FIXME: A color-mix() referencing currentcolor should compute to the function itself,
            //        to preserve inheritance; we mix eagerly with the current color instead.
            [&](Box<Css::ColorMix> const& mix) -> Color {
                return _mix(*mix, currentColor);
            }
        );
    }

    static Css::Color specify(Color const& value) {
        return value.visit([](auto const& v) -> Css::Color {
            return v;
        });
    }
};

export Gfx::Color resolve(Color const& value, Gfx::Color currentColor) {
    return value.visit(
        [](Gfx::Color const& srgb) {
            return srgb;
        },
        [&](Keywords::CurrentColor) {
            return currentColor;
        }
    );
}

export Gfx::Color toUsed(Css::Color const& value, Gfx::Color currentColor) {
    return resolve(computeValue(value, currentColor), currentColor);
}

Gfx::Color _mix(Css::ColorMix const& cm, Gfx::Color currentColor) {
    Gfx::Color lhsColor = toUsed(cm.lhs.color, currentColor);
    f64 lhsPerc = cm.lhs.perc
                      ? cm.lhs.perc->value()
                      : 100 - (cm.rhs.perc ? cm.rhs.perc->value() : 50);

    Gfx::Color rhsColor = toUsed(cm.rhs.color, currentColor);
    f64 rhsPerc = cm.rhs.perc
                      ? cm.rhs.perc->value()
                      : 100 - (cm.lhs.perc ? cm.lhs.perc->value() : 50);

    if (lhsPerc == rhsPerc and lhsPerc == 0) {
        logWarn("cannot mix colors when both have zero percentages");
        return Gfx::WHITE;
    }

    f64 rhsPercNorm = rhsPerc;

    if (lhsPerc + rhsPerc != 100)
        rhsPercNorm = rhsPercNorm / (lhsPerc + rhsPerc);
    else
        rhsPercNorm /= 100;

    Gfx::Color resColor = interpolate(cm.colorSpace, lhsColor, rhsColor, rhsPercNorm);
    if (lhsPerc + rhsPerc < 100)
        resColor = resColor.withOpacity((lhsPerc + rhsPerc) / 100.0);

    return resColor;
}

// MARK: Opacity ---------------------------------------------------------------
// https://drafts.csswg.org/css-color-4/#typedef-opacity-opacity-value

export template <>
struct ValueComputer<Css::OpacityValue> {
    static f64 compute(Css::OpacityValue const& value) {
        auto number = value.visit(
            [](Css::Number const& n) {
                return computeValue(n);
            },
            [](Css::Percentage const& percent) {
                return computeValue(percent, 1);
            }
        );

        return clamp(number, 0., 1.);
    }

    static Css::OpacityValue specify(f64 value) {
        return specifyValue<Css::Number>(value);
    }
};

} // namespace Vaev::Style

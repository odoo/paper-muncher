module;

#include <karm/macros>

export module Vaev.Engine:css.values.backgrounds;

import Karm.Core;
import Karm.Gfx;
import Karm.Math;
import Karm.Logger;

import :css.lexer;
import :css.parser;
import :css.values.base;
import :css.values.color;
import :css.values.images;
import :css.values.keywords;
import :css.values.numeric;

using namespace Karm;

namespace Vaev::Css {

// https://drafts.csswg.org/css-backgrounds/#typedef-line-width
export using LineWidth = Union<
    Keywords::Thin,
    Keywords::Medium,
    Keywords::Thick,
    Length>;

// https://drafts.csswg.org/css-backgrounds/#border-style
export template <>
struct ValueParser<Gfx::BorderStyle> {
    static Res<Gfx::BorderStyle> parse(Cursor<Sst>& c) {
        if (c.ended())
            return Error::invalidData("unexpected end of property");

        if (c.skip(Token::ident("none"))) {
            return Ok(Gfx::BorderStyle::NONE);
        } else if (c.skip(Token::ident("solid"))) {
            return Ok(Gfx::BorderStyle::SOLID);
        } else if (c.skip(Token::ident("dashed"))) {
            return Ok(Gfx::BorderStyle::DASHED);
        } else if (c.skip(Token::ident("dotted"))) {
            return Ok(Gfx::BorderStyle::DOTTED);
        } else if (c.skip(Token::ident("hidden"))) {
            return Ok(Gfx::BorderStyle::HIDDEN);
        } else if (c.skip(Token::ident("double"))) {
            return Ok(Gfx::BorderStyle::DOUBLE);
        } else if (c.skip(Token::ident("groove"))) {
            return Ok(Gfx::BorderStyle::GROOVE);
        } else if (c.skip(Token::ident("ridge"))) {
            return Ok(Gfx::BorderStyle::RIDGE);
        } else if (c.skip(Token::ident("outset"))) {
            return Ok(Gfx::BorderStyle::OUTSET);
        } else {
            return Error::invalidData("unknown border-style");
        }
    }
};

// https://drafts.csswg.org/css-backgrounds/#border-shorthands
export struct Border {
    LineWidth width = Keywords::MEDIUM;
    Gfx::BorderStyle style = Gfx::BorderStyle::NONE;
    Color color = Keywords::CURRENT_COLOR;

    void repr(Io::Emit& e) const {
        e("(border {} {} {})", width, style, color);
    }
};

export template <>
struct ValueParser<Border> {
    static Res<Border> parse(Cursor<Sst>& c) {
        Border border;
        bool widthSet = false;
        bool styleSet = false;
        bool colorSet = false;
        while (not c.ended()) {
            eatWhitespace(c);

            auto width = parseValue<LineWidth>(c);
            if (width) {
                if (widthSet)
                    return Error::invalidData("duplicated border width");
                border.width = width.expect();
                widthSet = true;
                continue;
            }

            auto color = parseValue<Color>(c);
            if (color) {
                if (colorSet)
                    return Error::invalidData("duplicated border color");
                border.color = color.expect();
                colorSet = true;
                continue;
            }

            auto style = parseValue<Gfx::BorderStyle>(c);
            if (style) {
                if (styleSet)
                    return Error::invalidData("duplicated border style");
                border.style = style.expect();
                styleSet = true;
                continue;
            }

            break;
        }

        return Ok(border);
    }
};

export template <typename T>
struct ValueParser<Math::Radii<T>> {
    static Res<Math::Radii<T>> parse(Cursor<Sst>& c) {
        if (c.ended())
            return Error::invalidData("unexpected end of input");

        eatWhitespace(c);
        auto value1 = parseValue<T>(c);
        if (not value1)
            return parsePostSlash(c, NONE);

        eatWhitespace(c);
        auto value2 = parseValue<T>(c);
        if (not value2)
            return parsePostSlash(c, Some(Math::Radii<T>{value1.take()}));

        eatWhitespace(c);
        auto value3 = parseValue<T>(c);
        if (not value3)
            return parsePostSlash(c, Some(Math::Radii<T>{value1.take(), value2.take()}));

        eatWhitespace(c);
        auto value4 = parseValue<T>(c);
        if (not value4) {
            auto topEndAndBottomStart = value2.take();
            return parsePostSlash(c, Some(Math::Radii<T>{value1.take(), topEndAndBottomStart, value3.take(), topEndAndBottomStart}));
        }

        return parsePostSlash(c, Some(Math::Radii<T>{value1.take(), value2.take(), value3.take(), value4.take()}));
    }

    static Res<Math::Radii<T>> parsePostSlash(Cursor<Sst>& c, Opt<Math::Radii<T>> maybeRadii) {
        // if parse a /
        // 1 value-- > border all(a, d, e, h)
        // 2 values-- > 1 = top - start + bottom - end 2 = the others
        // 3 values-- > 1 = top - start, 2 = top - end + bottom - start, 3 = bottom - end
        // 4 values-- > 1 = top - start, 2 = top - end 3 = bottom - end, 4 = bottom - start
        eatWhitespace(c);

        if (c.ended() or c.peek().token.data != "/"s)
            return maybeRadii.okOr(Error::invalidData("expected border radius"));

        auto radii = maybeRadii.unwrapOr(Math::Radii<T>{T{px(0)}});
        c.next();
        eatWhitespace(c);
        auto value1 = parseValue<T>(c);
        if (not value1) {
            return Ok(std::move(radii));
        }

        eatWhitespace(c);
        auto value2 = parseValue<T>(c);
        if (not value2) {
            radii.a = value1.expect();
            radii.d = value1.expect();
            radii.e = value1.expect();
            radii.h = value1.expect();
            return Ok(std::move(radii));
        }

        eatWhitespace(c);
        auto value3 = parseValue<T>(c);
        if (not value3) {
            radii.a = value1.expect();
            radii.d = value2.expect();
            radii.e = value1.expect();
            radii.h = value2.expect();
            return Ok(std::move(radii));
        }

        eatWhitespace(c);
        auto value4 = parseValue<T>(c);
        if (not value4) {
            radii.a = value1.expect();
            radii.d = value2.expect();
            radii.e = value3.expect();
            radii.h = value2.expect();

            return Ok(std::move(radii));
        }

        radii.a = value1.expect();
        radii.d = value2.expect();
        radii.e = value3.expect();
        radii.h = value4.expect();

        return Ok(std::move(radii));
    }
};

// https://drafts.csswg.org/css-backgrounds/#background-attachment
using BackgroundAttachment = Union<
    Keywords::Scroll,
    Keywords::Fixed,
    Keywords::Local>;

// https://drafts.csswg.org/css-backgrounds/#background-position
// <bg-position> = [
//   [ left | center | right | top | bottom | <length-percentage> ]
// |
//   [ left | center | right | <length-percentage> ]
//   [ top | center | bottom | <length-percentage> ]
// |
//   [ center | [ left | right ] <length-percentage>? ] &&
//   [ center | [ top | bottom ] <length-percentage>? ]
// ]
export struct BackgroundPosition {
    using HorizontalAnchor = Union<Keywords::Left, Keywords::Center, Keywords::Right>;
    using VerticalAnchor = Union<Keywords::Top, Keywords::Center, Keywords::Bottom>;

    HorizontalAnchor horizontalAnchor;
    LengthPercentage horizontal;
    VerticalAnchor verticalAnchor;
    LengthPercentage vertical;

    BackgroundPosition()
        : horizontalAnchor(Keywords::LEFT),
          horizontal(percent(0)),
          verticalAnchor(Keywords::TOP),
          vertical(percent(0)) {
    }

    BackgroundPosition(LengthPercentage horizontal, LengthPercentage vertical)
        : horizontalAnchor(Keywords::LEFT), horizontal(horizontal), verticalAnchor(Keywords::TOP), vertical(vertical) {
    }

    BackgroundPosition(HorizontalAnchor horizontalAnchor, LengthPercentage horizontal, VerticalAnchor verticalAnchor, LengthPercentage vertical)
        : horizontalAnchor(horizontalAnchor), horizontal(horizontal), verticalAnchor(verticalAnchor), vertical(vertical) {
    }

    static BackgroundPosition center() {
        return {Keywords::CENTER, percent(0), Keywords::CENTER, percent(0)};
    }

    void repr(Io::Emit& e) const {
        e("({} {}", horizontalAnchor, horizontal);
        e(" ");
        e("{} {})", verticalAnchor, vertical);
    }
};

export template <>
struct ValueParser<BackgroundPosition> {
    static Res<BackgroundPosition> parse(Cursor<Sst>& c) {
        if (c.ended())
            return Error::invalidData("unexpected end of input");

        using Item = Union<
            Keywords::Left,
            Keywords::Center,
            Keywords::Right,
            Keywords::Top,
            Keywords::Center,
            Keywords::Bottom,
            LengthPercentage>;

        InlineVec<Item, 4> items;
        for (int i = 0; i < 4 && not c.ended(); ++i) {
            eatWhitespace(c);
            auto item = parseValue<Item>(c);
            eatWhitespace(c);
            if (item)
                items.pushBack(item.expect());
            else
                break;
        }

        if (not items)
            return Error::invalidData("invalid background position");

        if (items.len() == 1) { // case 1
            if (items[0].is<Keywords::Bottom>() or items[0].is<Keywords::Top>())
                items.pushFront(Keywords::CENTER);
            else
                items.pushBack(Keywords::CENTER);
        }

        if (items.len() == 2) { // case 2
            if (items[0].is<Keywords::Center>() and (items[1].is<Keywords::Left>() or items[1].is<Keywords::Right>()))
                items.pushBack(items.popFront());

            BackgroundPosition::HorizontalAnchor hAnchor = Keywords::LEFT;
            LengthPercentage hValue = percent(0);
            BackgroundPosition::VerticalAnchor vAnchor = Keywords::TOP;
            LengthPercentage vValue = percent(0);

            try$(
                items[0].visit(
                    [&](Meta::Contains<Keywords::Left, Keywords::Right, Keywords::Center> auto& t) -> Res<> {
                        hAnchor = t;
                        return Ok();
                    },
                    [&](LengthPercentage& t) -> Res<> {
                        hValue = t;
                        return Ok();
                    },
                    [](auto&) -> Res<> {
                        return Error::invalidData("invalid horizontal anchor");
                    }
                )
            );

            try$(
                items[1].visit(
                    [&](Meta::Contains<Keywords::Bottom, Keywords::Top, Keywords::Center> auto& t) -> Res<> {
                        vAnchor = t;
                        return Ok();
                    },
                    [&](LengthPercentage& t) -> Res<> {
                        vValue = t;
                        return Ok();
                    },
                    [](auto&) -> Res<> {
                        return Error::invalidData("invalid vertical anchor");
                    }
                )
            );

            return Ok(BackgroundPosition(hAnchor, hValue, vAnchor, vValue));
        }

        // case 3
        BackgroundPosition::HorizontalAnchor hAnchor = Keywords::LEFT;
        LengthPercentage hValue = percent(0);
        bool hSet = false;

        BackgroundPosition::VerticalAnchor vAnchor = Keywords::TOP;
        LengthPercentage vValue = percent(0);

        usize secondPairIndex = 2;

        try$(
            items[0].visit(
                [&](Meta::Contains<Keywords::Left, Keywords::Right> auto& t) -> Res<> {
                    hAnchor = t;
                    hSet = true;

                    if (auto mesure = items[1].is<LengthPercentage>()) {
                        hValue = *mesure;
                    } else {
                        secondPairIndex = 1;
                    }

                    return Ok();
                },
                [&](Keywords::Center& t) -> Res<> {
                    hAnchor = t;
                    hSet = true;

                    secondPairIndex = 1;

                    return Ok();
                },
                [&](Meta::Contains<Keywords::Top, Keywords::Bottom> auto& t) -> Res<> {
                    vAnchor = t;

                    if (auto mesure = items[1].is<LengthPercentage>()) {
                        vValue = *mesure;
                    } else {
                        secondPairIndex = 1;
                    }

                    return Ok();
                },
                [](auto&) -> Res<> {
                    return Error::invalidData("invalid anchor");
                }
            )
        );

        try$(
            items[secondPairIndex].visit(
                [&](Meta::Contains<Keywords::Left, Keywords::Right> auto& t) -> Res<> {
                    if (hSet) {
                        if (hAnchor.is<Keywords::Center>()) { // the first center was aimed at the vertical part so we exchange
                            vAnchor = Keywords::CENTER;
                            vValue = hValue;
                        } else {
                            return Error::invalidData("expected vertical anchor");
                        }
                    }

                    hAnchor = t;

                    if (secondPairIndex + 1 < items.len()) {
                        if (auto mesure = items[secondPairIndex + 1].is<LengthPercentage>())
                            hValue = *mesure;
                        else {
                            return Error::invalidData("expected percent or length");
                        }
                    }

                    return Ok();
                },
                [&](Meta::Contains<Keywords::Top, Keywords::Bottom, Keywords::Center> auto& t) -> Res<> {
                    vAnchor = t;

                    if (secondPairIndex + 1 < items.len()) {
                        if (auto mesure = items[secondPairIndex + 1].is<LengthPercentage>())
                            vValue = *mesure;
                        else {
                            return Error::invalidData("unexpected last value");
                        }
                    }

                    return Ok();
                },
                [](auto&) -> Res<> {
                    return Error::invalidData("invalid anchor");
                }
            )
        );

        return Ok(BackgroundPosition(hAnchor, hValue, vAnchor, vValue));
    }
};

// https://drafts.csswg.org/css-backgrounds/#background-repeat
export struct BackgroundRepeat {
    enum _Val : u8 {
        NO = 0,
        X = 1 << 0,
        Y = 1 << 1,
        REPEAT = X | Y,
    };

    u8 _val;

    constexpr BackgroundRepeat(_Val val = REPEAT)
        : _val(static_cast<u8>(val)) {
    }

    void repr(Io::Emit& e) const {
        if (_val == NO) {
            e("no-repeat");
        } else if (_val == REPEAT) {
            e("repeat");
        } else {
            if (_val & X)
                e("repeat-x");
            if (_val & Y)
                e("repeat-y");
        }
    }
};

// https://drafts.csswg.org/css-backgrounds/#typedef-bg-layer
export struct BackgroundLayer {
    Opt<Image> image;
    BackgroundAttachment attachment = Keywords::FIXED;
    BackgroundPosition position;
    BackgroundRepeat repeat;

    void repr(Io::Emit& e) const {
        e("(background");
        e(" image={}", image);
        e(" attachment={}", attachment);
        e(" position={}", position);
        e(" repeat={}", repeat);
        e(")");
    }
};

// https://drafts.csswg.org/css-backgrounds/#typedef-shadow
export struct Shadow {
    // https://drafts.csswg.org/css-backgrounds/#box-shadow-horizontal-offset
    Length horizontalOffset;
    // https://drafts.csswg.org/css-backgrounds/#box-shadow-vertical-offset
    Length verticalOffset;
    // https://drafts.csswg.org/css-backgrounds/#box-shadow-blur-radius
    Opt<Length> blurRadius;
    // https://drafts.csswg.org/css-backgrounds/#box-shadow-spread-distance
    Opt<Length> spreadDistance;

    Opt<Color> color;
    bool inset;

    void repr(Io::Emit& e) const {
        e("(shadow");
        e(" horizontalOffset={}", horizontalOffset);
        e(" verticalOffset={}", verticalOffset);
        e(" spreadDistance={}", spreadDistance);
        e(" inset={}", inset);
        e(")");
    }
};

export template <>
struct ValueParser<Shadow> {
    static Res<Shadow> parse(Cursor<Sst>& c) {
        Opt<Pair<Length>> offset = NONE;
        Opt<Length> blurRadius = NONE;
        Opt<Length> spreadDistance = NONE;
        Opt<Color> color = NONE;
        bool inset = false;

        auto rollback = c.rollbackPoint();

        auto makeShadow = [&]() -> Res<Shadow> {
            if (not offset) {
                return Error::invalidData("missing shadow offset");
            }

            rollback.disarm();

            return Ok(Shadow{
                .horizontalOffset = std::move(offset->v0),
                .verticalOffset = std::move(offset->v1),
                .blurRadius = std::move(blurRadius),
                .spreadDistance = std::move(spreadDistance),
                .color = std::move(color),
                .inset = inset,
            });
        };

        while (true) {
            auto iterRollback = c.rollbackPoint();

            logInfo("iter");

            eatWhitespace(c);

            if (auto maybeColor = parseValue<Color>(c)) {
                if (color)
                    return makeShadow();

                iterRollback.disarm();
                color = Some(maybeColor.take());

                logInfo("parsed color: {}", color);

                continue;
            }

            if (auto maybeHorizontalOffset = parseValue<Length>(c)) {
                if (offset) {
                    return makeShadow();
                }

                logInfo("parsed horizontal: {}", maybeHorizontalOffset);

                eatWhitespace(c);

                offset = Some(Pair{maybeHorizontalOffset.take(), try$(parseValue<Length>(c))});

                logInfo("parsed full: {}", offset);

                eatWhitespace(c);

                if (auto maybeBlurRadius = parseValue<Length>(c)) {
                    blurRadius = Some(maybeBlurRadius.take());
                    eatWhitespace(c);
                    logInfo("parsed blur: {}", blurRadius);
                }

                if (auto maybeSpreadDistance = parseValue<Length>(c)) {
                    spreadDistance = Some(maybeSpreadDistance.take());
                    logInfo("parsed spread: {}", spreadDistance);
                }

                iterRollback.disarm();
                continue;
            }

            if (c.skip(Token::ident("inset"))) {
                if (inset)
                    return makeShadow();

                iterRollback.disarm();
                inset = true;
                continue;
            }

            return makeShadow();
        }
    }
};

export template <>
struct ValueSerializer<Shadow> {
    static Res<> serialize(Io::TextWriter& w, Shadow const& value) {
        try$(serializeValue(w, value.horizontalOffset));
        try$(w.writeRune(' '));
        try$(serializeValue(w, value.horizontalOffset));

        if (value.blurRadius) {
            try$(w.writeRune(' '));
            try$(serializeValue(w, *value.blurRadius));
        }

        if (value.spreadDistance) {
            try$(w.writeRune(' '));
            try$(serializeValue(w, *value.spreadDistance));
        }

        if (value.color) {
            try$(w.writeRune(' '));
            try$(serializeValue(w, *value.color));
        }

        if (value.inset) {
            try$(w.writeStr(" inset"s));
        }

        return Ok();
    }
};

} // namespace Vaev::Css

module;

#include <karm/macros>

export module Vaev.Engine:style.select.anb;

import Karm.Core;
import Karm.Diag;

import :css;
import :css.values;
import :style.values;

using namespace Karm;
using namespace Karm::Literals;

namespace Vaev::Style {

// https://www.w3.org/TR/css-syntax-3/#the-anb-type
export struct AnB {
    Integer a, b;

    void repr(Io::Emit& e) const {
        e("{}n{}{}", a, b < 0 ? ""s : "+"s, b);
    }

    bool operator==(AnB const&) const = default;

    bool match(usize index) const {
        // is index = An + B for a non-negative integer n >= 0
        Integer intIndex = (Integer)index - b;

        if (a == 0)
            return intIndex == 0;

        if (intIndex % a != 0)
            return false;

        return intIndex / a >= 0;
    }

    static Res<Integer> _parseAfterN(Cursor<Css::Sst>& cur) {
        eatWhitespace(cur);
        if (cur.ended())
            return Ok(0);

        if (cur.peek() == Css::Token::NUMBER) {
            if (cur->token.data[0] != '+' and cur->token.data[0] != '-')
                return Error::invalidData("expected '+' or '-' in AnB expression after 'n'");

            return Ok(try$(parseValue<Integer>(cur)));
        } else if (cur.peek() == Css::Token::DELIM) {
            if (cur->token.data != "+"s and cur->token.data != "-"s)
                return Error::invalidData("expected '+' or '-' in AnB expression after 'n'");

            bool isNegative = false;
            if (cur->token.data == "-"s)
                isNegative = true;
            cur.next();
            eatWhitespace(cur);

            if (not cur.ended() and (cur->token.data[0] == '+' or cur->token.data[0] == '-'))
                return Error::invalidData("unexpected '+' or '-' in AnB expression after 'n'");
            Integer unsigedB = try$(parseValue<Integer>(cur));
            return Ok(isNegative ? -unsigedB : unsigedB);
        }

        return Ok(0);
    }

    static Res<Integer> _parseAfterNDash(Cursor<Css::Sst>& cur) {
        eatWhitespace(cur);
        if (cur.ended() or cur.peek() != Css::Token::NUMBER)
            return Error::invalidData("expected number");

        if (not isAsciiDigit(cur->token.data[0]))
            return Error::invalidData("expected unsigned number");

        return Ok(try$(parseValue<Integer>(cur)));
    }

    static Res<Integer> _parseNTail(Io::SScan& s, Cursor<Css::Sst>& cur) {
        if (not s.skip('n') and not s.skip('N'))
            return Error::invalidData("expected 'n' in AnB expression");

        if (s.ended())
            return _parseAfterN(cur);

        if (not s.skip('-'))
            return Error::invalidData("ill-formed 'n' in AnB expression");

        if (s.ended())
            return Ok(-try$(_parseAfterNDash(cur)));

        if (not isAsciiDigit(s.peek()))
            return Error::invalidData("expected digits after 'n-' in AnB expression");

        Integer b = try$(Io::atoi(s).okOr(Error::invalidData("invalid B in AnB expression")));
        if (not s.ended())
            return Error::invalidData("invalid B in AnB expression");

        return Ok(-b);
    }

    static Res<AnB> _parseIdent(Cursor<Css::Sst>& cur, bool precededByPlus) {
        Io::SScan s = cur->token.data.str();
        cur.next();
        eatWhitespace(cur);

        Integer a = 1;
        if (s.skip('-')) {
            if (precededByPlus)
                return Error::invalidData("unexpected '+' before negative A in AnB expression");
            a = -1;
        }

        return Ok(AnB{a, try$(_parseNTail(s, cur))});
    }

    static Res<AnB> _parseDimension(Cursor<Css::Sst>& cur, bool precededByPlus) {
        Io::SScan s = cur->token.data.str();
        cur.next();
        eatWhitespace(cur);

        Integer a = try$(Io::atoi(s).okOr(Error::invalidData("expected integer for A in AnB expression")));

        if (a < 0 and precededByPlus)
            return Error::invalidData("unexpected '+' before negative A in AnB expression");

        return Ok(AnB{a, try$(_parseNTail(s, cur))});
    }

    // https://www.w3.org/TR/css-syntax-3/#the-anb-type
    static Res<AnB> parse(Cursor<Css::Sst>& cur) {
        eatWhitespace(cur);

        if (cur.ended())
            return Error::invalidData("expected AnB expression");

        if (cur.peek() == Css::Token::IDENT) {
            auto ident = cur->token.data.str();
            if (eqCi(ident, "odd"s) or eqCi(ident, "even"s)) {
                cur.next();
                return Ok(AnB{2, eqCi(ident, "odd"s)});
            }
        }

        if (cur.peek() == Css::Token::NUMBER) {
            return Ok(AnB{0, try$(parseValue<Integer>(cur))});
        }

        bool precededByPlus = false;
        if (cur.peek() == Css::Token::DELIM and cur->token.data == "+"s) {
            cur.next();
            if (cur.ended() or cur.peek() == Css::Token::WHITESPACE)
                return Error::invalidData("expected 'n' after '+' in AnB expression");
            precededByPlus = true;
        }

        if (cur.peek() == Css::Token::IDENT) {
            return Ok(try$(_parseIdent(cur, precededByPlus)));
        } else if (cur.peek() == Css::Token::DIMENSION) {
            return Ok(try$(_parseDimension(cur, precededByPlus)));
        }

        return Error::invalidData("expected AnB expression");
    }

    static Res<AnB> parse(Io::SScan& s) {
        Css::Lexer lex = s;
        Diag::Collector diags = Diag::Collector::ignore();
        auto val = consumeSelector(lex, diags);
        Cursor<Css::Sst> c{val};
        return parse(c);
    };

    static Res<AnB> parse(Str input) {
        Io::SScan s{input};
        return parse(s);
    };
};

} // namespace Vaev::Style

module;

#include <karm/macros>

export module Vaev.Engine:style.page;

import Karm.Core;
import Karm.Logger;

import :dom.element;
import :style.decls;
import :style.origin;
import :style.select;

namespace Vaev::Style {

// https://drafts.csswg.org/css-page-3/#margin-at-rules
#define FOREACH_PAGE_AREA(ITER)                                                     \
    ITER(TOP_LEFT_CORNER, "top-left-corner", "::-vaev-top-left-corner")             \
    ITER(TOP_LEFT, "top-left", "::-vaev-top-left")                                  \
    ITER(TOP_CENTER, "top-center", "::-vaev-top-center")                            \
    ITER(TOP_RIGHT, "top-right", "::-vaev-top-right")                               \
    ITER(TOP_RIGHT_CORNER, "top-right-corner", "::-vaev-top-right-corner")          \
    ITER(RIGHT_TOP, "right-top", "::-vaev-right-top")                               \
    ITER(RIGHT_MIDDLE, "right-middle", "::-vaev-right-middle")                      \
    ITER(RIGHT_BOTTOM, "right-bottom", "::-vaev-right-bottom")                      \
    ITER(BOTTOM_RIGHT_CORNER, "bottom-right-corner", "::-vaev-bottom-right-corner") \
    ITER(BOTTOM_RIGHT, "bottom-right", "::-vaev-bottom-right")                      \
    ITER(BOTTOM_CENTER, "bottom-center", "::-vaev-bottom-center")                   \
    ITER(BOTTOM_LEFT, "bottom-left", "::-vaev-bottom-left")                         \
    ITER(BOTTOM_LEFT_CORNER, "bottom-left-corner", "::-vaev-bottom-left-corner")    \
    ITER(LEFT_BOTTOM, "left-bottom", "::-vaev-left-bottom")                         \
    ITER(LEFT_MIDDLE, "left-middle", "::-vaev-left-middle")                         \
    ITER(LEFT_TOP, "left-top", "::-vaev-left-top")

export enum struct PageArea {
#define ITER(ID, ...) ID,
    FOREACH_PAGE_AREA(ITER)
#undef ITER
        _LEN,
};

export Symbol pageAreaPseudoElement(PageArea area) {
    switch (area) {
#define ITER(ID, NAME, PSEUDO) \
    case PageArea::ID:         \
        return Symbol::from(PSEUDO);
        FOREACH_PAGE_AREA(ITER)
#undef ITER
    case PageArea::_LEN:
        unreachable();
    }
}

// https://drafts.csswg.org/css-page-3/#typedef-page-selector
struct PageSelector {
    Opt<Symbol> name = NONE;
    Vec<PseudoClassSelector> pseudoPages = {};

    void repr(Io::Emit& e) const {
        // TODO
        e("(page-selector name={} pseudoPages={})", name, pseudoPages);
    }
};

// https://drafts.csswg.org/css-page-3/#typedef-page-selector-list
using PageSelectorList = Vec<PageSelector>;

export Opt<PageArea> parsePageArea(Css::Token const& tok) {
    Str name = next(tok.data);

#define ITER(ID, NAME, PSEUDO) \
    if (name == NAME)          \
        return Some(PageArea::ID);
    FOREACH_PAGE_AREA(ITER)
#undef ITER

    logWarn("unknown page area: {}", name);

    return NONE;
}

export Res<PageSelector> parsePageSelector(Cursor<Css::Sst>& s) {
    if (s.ended())
        return Error::invalidData("unexpected end of content");

    PageSelector res;

    if (s.peek() == Css::Token::IDENT) {
        res.name = Some(Symbol::from(s.peek().token.data));
        s.next();
    }

    while (s.skip(Css::Token::COLON)) {
        if (not s.ended() and s.peek() == Css::Token::IDENT) {
            if (s.peek() == Css::Token::ident("left")) {
                res.pseudoPages.pushBack(PseudoClassSelector{PseudoClass::VAEV_LEFT});
                s.next();
                continue;
            } else if (s.peek() == Css::Token::ident("right")) {
                res.pseudoPages.pushBack(PseudoClassSelector{PseudoClass::VAEV_RIGHT});
                s.next();
                continue;
            } else if (s.peek() == Css::Token::ident("first")) {
                res.pseudoPages.pushBack(PseudoClassSelector{PseudoClass::VAEV_FIRST});
                s.next();
                continue;
            } else if (s.peek() == Css::Token::ident("blank")) {
                res.pseudoPages.pushBack(PseudoClassSelector{PseudoClass::VAEV_BLANK});
                s.next();
                continue;
            }
        }

        return Error::invalidData("invalid pseudo-page");
    }

    return Ok(std::move(res));
}

export Res<PageSelectorList> parsePageSelectorList(Cursor<Css::Sst>& s) {
    PageSelectorList res;

    bool first = true;

    Css::eatWhitespace(s);

    while (not s.ended()) {
        if (not first) {
            if (not s.skip(Css::Token::COMMA))
                return Error::invalidData("expected ',' between page selectors");
            Css::eatWhitespace(s);
        }

        auto pageSelector = try$(parsePageSelector(s));

        Css::eatWhitespace(s);

        Css::eatWhitespace(s);

        res.pushBack(std::move(pageSelector));

        if (first)
            first = false;
    }

    return Ok(std::move(res));
}



} // namespace Vaev::Style

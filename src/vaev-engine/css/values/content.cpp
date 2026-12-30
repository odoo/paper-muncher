module;

#include <karm/macros>

export module Vaev.Engine:css.values.content;

import Karm.Core;

import :css.lexer;
import :css.parser;
import :css.values.base;
import :css.values.gcpm;
import :css.values.keywords;
import :css.values.lists;

using namespace Karm;

namespace Vaev::Css {

// https://drafts.csswg.org/css-content/#typedef-content-list
// TODO: <quote>, <attr()>, contents, <image>, <leader()>, <target>, <symbolic-glyph>, <string()>

export using ContentItem = Union<
    String,
    CounterFunc,
    CountersFunc>;

export using ContentList = Vec<ContentItem>;

// https://drafts.csswg.org/css-content-3/#content-property
export using ContentValue = Union<
    Keywords::Normal,
    Keywords::None,
    ContentList,
    ElementFunc>;

} // namespace Vaev::Css

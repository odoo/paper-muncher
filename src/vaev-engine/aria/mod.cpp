export module Vaev.Engine:aria;

import Karm.A11y;
import :dom.element;

using namespace Karm;

namespace Vaev::Aria {

// https://www.w3.org/TR/html-aam-1.0/
Opt<A11y::Role> _implicitRole(Gc::Ref<Dom::Element> el) {
    if (el->qualifiedName == Html::A_TAG) {
        // https://www.w3.org/TR/html-aam-1.0/#el-a
        if (el->hasAttributeUnqualified("href"))
            return Some(A11y::Role::LINK);

        // https://www.w3.org/TR/html-aam-1.0/#el-a-no-href
        return Some(A11y::Role::GENERIC);
    }
    // https://www.w3.org/TR/html-aam-1.0/#el-abbr
    else if (el->qualifiedName == Html::ABBR_TAG) {
        return NONE;
    }
    // https://www.w3.org/TR/html-aam-1.0/#el-address
    else if (el->qualifiedName == Html::ADDRESS_TAG) {
        return Some(A11y::Role::GROUP);
    }
    // https://www.w3.org/TR/html-aam-1.0/#el-area
    else if (el->qualifiedName == Html::AREA_TAG) {
        // https://www.w3.org/TR/html-aam-1.0/#el-area
        if (el->hasAttributeUnqualified("href"))
            return Some(A11y::Role::LINK);

        // https://www.w3.org/TR/html-aam-1.0/#el-area-no-href
        return Some(A11y::Role::GENERIC);
    }
    // https://www.w3.org/TR/html-aam-1.0/#el-article
    else if (el->qualifiedName == Html::ARTICLE_TAG) {
        return Some(A11y::Role::ARTICLE);
    }

    return NONE;
}

} // namespace Vaev::Aria

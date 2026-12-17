export module Vaev.Engine:dom.document;

import Karm.Font;
import Karm.Gc;
import Karm.Ref;
import Karm.Sys;

import :dom.element;
import :dom.node;
import :style.props.base;
import :style.props.registry;
import :style.stylesheet;

namespace Vaev::Dom {

// https://dom.spec.whatwg.org/#interface-documentfragment
export struct DocumentFragment : Node {
    static constexpr auto TYPE = NodeType::DOCUMENT_FRAGMENT;

    NodeType nodeType() const override {
        return TYPE;
    }

    bool is(Meta::Id id) const override {
        return id == Meta::idOf<DocumentFragment>() or PlatformObject::is(id);
    }
};

export enum struct QuirkMode {
    NO,
    LIMITED,
    YES
};

// https://dom.spec.whatwg.org/#concept-document-type
export enum struct DocumentKind {
    XML,
    HTML,
};

// https://dom.spec.whatwg.org/#interface-document
export struct Document : Node {
    static constexpr auto TYPE = NodeType::DOCUMENT;

    Ref::Url _url;
    DocumentKind _kind;
    Ref::Uti _uti;
    QuirkMode quirkMode = QuirkMode::NO;

    String xmlVersion;
    String xmlEncoding;
    String xmlStandalone = "no"s; // https://www.w3.org/TR/xml/#NT-SDDecl

    // https://drafts.csswg.org/cssom/#dom-documentorshadowroot-stylesheets
    Gc::Ref<Style::StyleSheetList> styleSheets;

    // https://drafts.css-houdini.org/css-properties-values-api/#dom-window-registeredpropertyset-slot
    Style::RegisteredPropertySet registeredPropertySet = Style::defaultRegistry();

    Rc<Font::Database> fontDatabase;
    Style::CounterStyleSet counters = {};

    struct PageContext {
        Style::StyleSheetList _styleSheets = {};
        // Syntetic DOM fragment that reflects the current page structure if any.
        Gc::Ptr<DocumentFragment> dom = nullptr;

        Gc::Ptr<Document> header = nullptr;
        Gc::Ptr<Document> footer = nullptr;

        PageContext() {
            _styleSheets.add(Style::StyleSheet{});
        }

        Rc<Style::StyleSheet> styleSheet() {
            return _styleSheets.items[0];
        }
    };

    PageContext pageContext;

    static Gc::Ref<Document> create(Gc::Heap& heap, Ref::Url url, DocumentKind kind, Ref::Uti contentType) {
        auto styleSheets = heap.alloc<Style::StyleSheetList>();
        auto doc = heap.alloc<Dom::Document>(url, kind, contentType, styleSheets);
        return doc;
    }

    Document(Ref::Url url, DocumentKind kind, Ref::Uti uti, Gc::Ref<Style::StyleSheetList> styleSheets)
        : _url(url),
          _kind(kind),
          _uti(uti),
          styleSheets(styleSheets),
          fontDatabase(makeRc<Font::Database>(Font::globalDatabase())) {
    }

    NodeType nodeType() const override {
        return TYPE;
    }

    bool is(Meta::Id id) const override {
        return id == Meta::idOf<Document>() or PlatformObject::is(id);
    }

    String title() const {
        for (auto node : iterDepthFirst()) {
            if (auto element = node->as<Element>())
                if (element->qualifiedName == Html::TITLE_TAG) {
                    return element->textContent();
                }
        }
        return ""s;
    }

    Ref::Url const& url() const {
        return _url;
    }

    // https://dom.spec.whatwg.org/#concept-document-type
    DocumentKind kind() const {
        return _kind;
    }

    // https://dom.spec.whatwg.org/#html-document
    bool isHtmlDocument() const {
        // A document is said to be an XML document if its type is "xml"; otherwise an HTML document.
        return _kind != DocumentKind::XML;
    }

    // https://dom.spec.whatwg.org/#ref-for-dom-document-contenttype%E2%91%A0
    Ref::Uti contentType() const {
        return _uti;
    }

    // https://dom.spec.whatwg.org/#document-element
    Gc::Ptr<Element> documentElement() const {
        for (auto child = firstChild(); child; child = child->nextSibling())
            if (auto el = child->as<Element>())
                return *el;
        return nullptr;
    }

    // https://html.spec.whatwg.org/multipage/dom.html#dom-document-body-dev
    Gc::Ptr<Element> body() const {
        auto document = documentElement();

        if (not document)
            return nullptr;

        if (document->qualifiedName != Html::HTML_TAG)
            return nullptr;

        for (auto child : document->iterChildren()) {
            if (auto el = child->as<Element>();
                el and el->qualifiedName == Html::BODY_TAG)
                return *el;
        }

        return nullptr;
    }

    Rc<Style::ComputedValues> initialComputedValues() const {
        auto initialStyle = registeredPropertySet.initialComputedValues();
        initialStyle->setCustomProp("-vaev-url", {Css::Token::string(Io::format("\"{}\"", url()))});
        initialStyle->setCustomProp("-vaev-title", {Css::Token::string(Io::format("\"{}\"", title()))});
        initialStyle->setCustomProp("-vaev-datetime", {Css::Token::string(Io::format("\"{}\"", Sys::now()))});
        return initialStyle;
    }
};

} // namespace Vaev::Dom

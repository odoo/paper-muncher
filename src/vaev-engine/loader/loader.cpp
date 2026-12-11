module;

#include <karm/macros>

export module Vaev.Engine:loader.loader;

import Karm.Core;
import Karm.Debug;
import Karm.Gc;
import Karm.Http;
import Karm.Image;
import Karm.Logger;
import Karm.Md;
import Karm.Ref;
import Karm.Sys;

import :dom.document;
import :html;
import :style;
import :xml;

namespace Vaev::Loader {

// https://mimesniff.spec.whatwg.org/#computed-mime-type
// https://mimesniff.spec.whatwg.org/#determining-the-computed-mime-type-of-a-resource
static Ref::Uti _determineComputedType(Ref::Url url, Rc<Http::Response> response, Bytes body) {
    auto contentType = response->header.contentType().unwrapOr(Ref::Uti::PUBLIC_DATA);

    if (contentType == Ref::Uti::PUBLIC_DATA)
        contentType = Ref::Uti::fromSuffix(url.path.suffix());

    if (contentType == Ref::Uti::PUBLIC_DATA) {
        contentType = Ref::sniffBytes(bytes(body));
        logWarn("{} has unspecified content-type, sniffing yielded '{}'", url, contentType);
    }

    return contentType;
}

// https://html.spec.whatwg.org/#navigate-html
static Res<Gc::Ref<Dom::Document>> _loadHtmlDocument(Gc::Heap& heap, Ref::Url url, Ref::Uti contentType, Str body) {
    auto dom = Dom::Document::create(heap, url, Dom::DocumentKind::HTML, contentType);
    Html::HtmlParser parser{heap, dom};
    Diag::Collector diags;
    parser.write(body, diags);
    if (diags.any()) {
        Diag::SimpleRenderer render{url};
        render.render(Sys::err(), diags);
    }
    return Ok(dom);
}

// https://html.spec.whatwg.org/#read-xml
static Res<Gc::Ref<Dom::Document>> _loadXmlDocument(Gc::Heap& heap, Ref::Url url, Ref::Uti contentType, Str body) {
    auto dom = Dom::Document::create(heap, url, Dom::DocumentKind::XML, contentType);
    Io::SScan scan{body};
    Xml::XmlParser parser{heap};
    try$(parser.parse(scan, NONE, *dom));
    return Ok(dom);
}

// https://html.spec.whatwg.org/#read-text
static Res<Gc::Ref<Dom::Document>> _loadTextDocument(Gc::Heap& heap, Ref::Url url, Ref::Uti contentType, Str body) {
    auto dom = Dom::Document::create(heap, url, Dom::DocumentKind::HTML, contentType);
    auto text = heap.alloc<Dom::Text>();
    text->appendData(body);
    auto bodyEl = heap.alloc<Dom::Element>(Html::BODY_TAG);
    bodyEl->appendChild(text);
    dom->appendChild(bodyEl);
    return Ok(dom);
}

// https://html.spec.whatwg.org/#read-media
static Res<Gc::Ref<Dom::Document>> _loadMediaDocument(Gc::Heap& heap, Ref::Url url, Ref::Uti contentType) {
    auto dom = Dom::Document::create(heap, url, Dom::DocumentKind::HTML, contentType);
    auto element = heap.alloc<Dom::Element>(Html::IMG_TAG);
    element->setAttribute(Html::SRC_ATTR, url.str());
    auto bodyEl = heap.alloc<Dom::Element>(Html::BODY_TAG);
    bodyEl->appendChild(element);
    dom->appendChild(bodyEl);
    return Ok(dom);
}

// https://html.spec.whatwg.org/#populating-a-session-history-entry:navigate-html
Async::Task<Gc::Ref<Dom::Document>> _loadDocumentAsync(Gc::Heap& heap, Ref::Url url, Rc<Http::Response> resp, Async::CancellationToken ct) {
    if (not resp->body)
        co_return Error::invalidInput("response body is missing");

    auto body = co_trya$(Aio::readAllTextAsync<Utf8>(**resp->body, ct));

    // 1. Let type be the computed type of navigationParams's response.
    auto contentType = _determineComputedType(url, resp, bytes(body));

    // 2. If the user agent has been configured to process resources of the
    //    given type using some mechanism other than rendering the content
    //    in a navigable, then skip this step. Otherwise, if the type is one
    //    of the following types:

    // an HTML MIME type
    if (contentType.conformsTo(Ref::Uti::PUBLIC_HTML)) {
        // Return the result of loading an HTML document, given navigationParams.
        co_return _loadHtmlDocument(heap, url, contentType, body);
    }
    // an XML MIME type that is not an explicitly supported XML MIME type
    else if (contentType.conformsTo(Ref::Uti::PUBLIC_XML)) {
        // Return the result of loading an XML document given navigationParams and type.
        co_return _loadXmlDocument(heap, url, contentType, body);
    }
    // NOSPEC: Handle markdown as HTML MIME type
    else if (contentType.conformsTo(Ref::Uti::PUBLIC_MARKDOWN)) {
        auto doc = Md::parse(body);
        auto props = co_try$(Md::RenderProps::from(doc.frontmatter));
        auto rendered = Md::render(doc, props);
        co_return _loadHtmlDocument(heap, url, contentType, rendered);
    }
    // a JavaScript MIME type
    // a JSON MIME type that is not an explicitly supported JSON MIME type
    // "text/css"
    // "text/plain"
    // "text/vtt"
    else if (contentType.conformsTo(Ref::Uti::PUBLIC_TEXT)) {
        // Return the result of loading a text document given navigationParams and type.
        co_return _loadTextDocument(heap, url, contentType, body);
    }
    // a supported image, video, or audio type
    else if (contentType.conformsTo(Ref::Uti::PUBLIC_IMAGE) or contentType.conformsTo(Ref::Uti::PUBLIC_AV)) {
        // Return the result of loading a media document given navigationParams and type.
        co_return _loadMediaDocument(heap, url, contentType);
    } else {
        logError("unsupported content type: {}", contentType);
        co_return Error::invalidInput("unsupported content type");
    }
}

Async::Task<Gfx::Snapshot> _fetchImageContentAsync(Http::Client& client, Ref::Url url, Async::CancellationToken ct);

Opt<Style::Rule> _adaptForPageTree(Style::Rule const& rule, bool insideSizeDependentMedia = false) {
    auto makePageSelector = [](Vec<Style::SubclassSelector> subclasses = {}) {
        return Style::ComplexSelector{
            .rhs = Style::ComplexSelectorUnit{
                .selector = Some(Style::CompoundSelector{
                    .type = Some(Style::TypeSelector{
                        .qualifiedName = Style::QualifiedNameSelector{
                            NonStandard::NAMESPACE,
                            NonStandard::PAGE_TAG.name,
                        },
                    }),
                    .subclasses = std::move(subclasses),
                }),
            },
        };
    };

    return rule.visit(
        [&](Style::PageRule const& pageRule) -> Opt<Style::Rule> {
            Style::StyleRule pageStyleRule;
            pageStyleRule.origin = pageRule.origin;

            if (isEmpty(pageRule.selectors))
                pageStyleRule.selectors.pushBack(makePageSelector());

            for (auto const& pageSelector : pageRule.selectors) {
                Vec<Style::SubclassSelector> subclasses;
                for (auto const& pseudoPage : pageSelector.pseudoPages) {
                    subclasses.pushBack(pseudoPage);
                }

                // TODO: Support for page name
                pageStyleRule.selectors.pushBack(makePageSelector(std::move(subclasses)));
            }

            pageStyleRule.declarations.ensure(pageRule.declarations.len());
            for (auto const& decl : pageRule.declarations) {
                // https://drafts.csswg.org/css-page-3/#page-size-prop
                // If a size property declaration is qualified by a width, height, device-width, device-height, aspect-ratio,
                // device-aspect-ratio or orientation media query [MEDIAQ] (or other conditional on the size of the paper), then
                // the declaration must be ignored. Media queries do not honor size: they assume the paper size that would be
                // chosen if no @page rules were specified.
                if (insideSizeDependentMedia and decl.property->registration->name == Style::Properties::SIZE) {
                    logWarn("ignored 'size' property because @page is inside a size dependent @media");
                } else {
                    pageStyleRule.declarations.pushBack(decl);
                }
            }

            Opt<Rc<Style::SelectorList>> parent = NONE;

            for (auto const& marginRule : pageRule.margins) {
                if (isEmpty(marginRule.declarations))
                    continue;

                if (not parent)
                    parent = Some(makeRc<Style::SelectorList>(pageStyleRule.selectors));

                Style::StyleRule marginStyleRule;

                marginStyleRule.selectors.pushBack(Style::ComplexSelector{
                    .rhs = Style::ComplexSelectorUnit{
                        .selector = Some(Style::CompoundSelector{
                            .subclasses = {
                                Style::NestingSelector{
                                    .parent = parent,
                                },
                            },
                        }),
                        .pseudo = {
                            Style::PseudoCompoundSelector{.pseudoElement = Style::PseudoElementSelector{Style::pageAreaPseudoElement(marginRule.area)}},
                        },
                    },
                });

                marginStyleRule.declarations = marginRule.declarations;

                pageStyleRule.rules.pushBack(std::move(marginStyleRule));
            }

            return Some(std::move(pageStyleRule));
        },
        [&](Style::MediaRule const& mediaRule) -> Opt<Style::Rule> {
            Style::MediaRule res = {
                .media = mediaRule.media,
                .rules = {},
            };

            for (auto const& childRule : mediaRule.rules) {
                // FIXME: Check that the media-query actually depends on size features.
                if (auto adapted = _adaptForPageTree(childRule, true))
                    res.rules.pushBack(adapted.take());
            }

            if (isEmpty(res.rules)) {
                return NONE;
            }

            return Some(std::move(res));
        },
        [&](Style::SupportsRule const& supportsRule) -> Opt<Style::Rule> {
            Style::SupportsRule res = {
                ._matched = supportsRule._matched,
                .rules = {},
            };

            for (auto const& childRule : supportsRule.rules) {
                if (auto adapted = _adaptForPageTree(childRule, insideSizeDependentMedia))
                    res.rules.pushBack(adapted.take());
            }

            if (isEmpty(res.rules)) {
                return NONE;
            }

            return Some(std::move(res));
        },
        [&](auto const&) -> Opt<Style::Rule> {
            // TODO
            return NONE;
        }
    );
}

export struct ResourceLoader {
    Rc<Http::Client> _client;
    Map<Ref::Url, Rc<Style::StyleSheet>> _stylesheets;
    Map<Ref::Url, Gfx::Snapshot> _images;

    ResourceLoader(Rc<Http::Client> client)
        : _client(std::move(client)) {}

    static Rc<ResourceLoader> create(Rc<Http::Client> client = Http::defaultClient()) {
        return makeRc<ResourceLoader>(std::move(client));
    }

    Http::Client& client() {
        return *_client;
    }

    Async::Task<Rc<Style::StyleSheet>> fetchStylesheetAsync(Dom::Document& document, Ref::Url url, Style::Origin origin, Async::CancellationToken ct) {
        if (auto cached = _stylesheets.lookup(url))
            co_return Ok(cached.take());

        auto resp = co_trya$(_client->getAsync(url, ct));
        if (not resp->body)
            co_return Error::notFound("could not load stylesheet");

        auto respBody = resp->body.expect();
        auto buf = co_trya$(Aio::readAllTextAsync<Utf8>(*respBody, ct));

        Io::SScan s{buf};
        Diag::Collector diags;
        auto stylesheet = Style::StyleSheet::parse(document.registeredPropertySet, s, diags, url, origin);

        if (diags.any()) {
            Diag::SimpleRenderer render{url};
            render.render(Sys::err(), diags);
        }

        for (auto const& rule : stylesheet.rules) {
            if (auto adapted = _adaptForPageTree(rule)) {
                document.pageContext.styleSheet()->add(adapted.take());
            }
        }

        auto sheet = makeRc<Style::StyleSheet>(std::move(stylesheet));
        _stylesheets.put(url, sheet);

        co_return Ok(sheet);
    }

    Async::Task<Gfx::Snapshot> fetchImageAsync(Ref::Url url, Async::CancellationToken ct) {
        if (auto cached = _images.lookup(url))
            co_return Ok(cached.take());

        auto image = co_trya$(_fetchImageContentAsync(*_client, url, ct));
        _images.put(url, image);
        co_return Ok(image);
    }
};

export Async::Task<Gc::Ref<Dom::Document>> viewSourceAsync(Gc::Heap& heap, ResourceLoader& loader, Ref::Url const& url, Async::CancellationToken ct) {
    auto resp = co_trya$(loader.client().getAsync(url, ct));
    if (not resp->body)
        co_return Error::invalidInput("response body is missing");
    auto respBody = resp->body.expect();
    auto buf = co_trya$(Aio::readAllTextAsync<Utf8>(*respBody, ct));

    auto dom = Dom::Document::create(heap, url, Dom::DocumentKind::HTML, Ref::Uti::PUBLIC_TEXT);
    auto body = heap.alloc<Dom::Element>(Html::BODY_TAG);
    dom->appendChild(body);
    auto pre = heap.alloc<Dom::Element>(Html::PRE_TAG);
    body->appendChild(pre);
    auto text = heap.alloc<Dom::Text>(buf);
    pre->appendChild(text);

    co_return Ok(dom);
}

Gfx::Snapshot _missingImagePlaceholder() {
    return Gfx::Snapshot::from(Karm::Image::loadOrFallback("bundle://vaev-engine/missing.qoi"_url).expect());
}

Async::Task<> _fetchResourcesAsync(ResourceLoader& loader, Dom::Document& document, Gc::Ref<Dom::Node> node, Async::CancellationToken ct) {
    auto el = node->as<Dom::Element>();

    // https://html.spec.whatwg.org/multipage/scripting.html#the-template-element
    if (el and el->qualifiedName == Html::TEMPLATE_TAG)
        co_return Ok();

    if (el and el->qualifiedName == Html::IMG_TAG) {
        auto src = el->getAttribute(Html::SRC_ATTR);
        if (not src) {
            el->imageContent = Some(_missingImagePlaceholder());
            logWarn("image element missing src attribute");
            co_return Error::invalidInput("link element missing src");
        }

        auto url = Ref::Url::parse(*src, Some(node->baseURI()));
        auto image = co_await loader.fetchImageAsync(url, ct);
        if (not image) {
            el->imageContent = Some(_missingImagePlaceholder());
            logWarn("failed to fetch image from {}: {}", url, image);
            co_return Error::invalidInput("failed to fetch image");
        }

        el->imageContent = Some(image.take());
    } else if (el and (el->qualifiedName == Html::STYLE_TAG or el->qualifiedName == Svg::STYLE_TAG)) {
        auto text = el->textContent();
        Io::SScan textScan{text};
        Diag::Collector diags;
        auto sheet = Style::StyleSheet::parse(document.registeredPropertySet, textScan, diags, node->baseURI());

        if (diags.any()) {
            Diag::SimpleRenderer render{Io::format("{}:<style>", node->baseURI())};
            render.render(Sys::err(), diags);
        }

        for (auto const& rule : sheet.rules) {
            if (auto adapted = _adaptForPageTree(rule)) {
                document.pageContext.styleSheet()->add(adapted.take());
            }
        }

        document.styleSheets->add(std::move(sheet));
    } else if (el and el->qualifiedName == Html::LINK_TAG) {
        auto rel = el->getAttribute(Html::REL_ATTR);
        if (rel == "stylesheet"s) {
            auto href = el->getAttribute(Html::HREF_ATTR);
            if (not href) {
                logWarn("link element missing href attribute");
                co_return Error::invalidInput("link element missing href");
            }

            auto url = Ref::Url::parse(*href, Some(node->baseURI()));
            auto sheet = co_await loader.fetchStylesheetAsync(document, url, Style::Origin::AUTHOR, ct);

            if (not sheet) {
                logWarn("failed to fetch stylesheet from {}: {}", url, sheet);
                co_return Error::invalidInput("failed to fetch stylesheet");
            }

            document.styleSheets->add(sheet.take());
        }
    } else {
        for (auto child = node->firstChild(); child; child = child->nextSibling())
            (void)co_await _fetchResourcesAsync(loader, document, *child, ct);
    }

    co_return Ok();
}

Async::_Task<Rc<Font::Database>> _loadFontfacesAsync(Http::Client& client, Dom::Document const& document, Async::CancellationToken ct);

static auto dumpDom = Debug::Flag::debug("web-dom", "Dump the loaded DOM tree");
static auto dumpStylesheets = Debug::Flag::debug("web-stylesheets", "Dump the loaded stylesheets");

// https://fetch.spec.whatwg.org/#scheme-fetch
export Async::Task<Gc::Ref<Dom::Document>> fetchDocumentAsync(Gc::Heap& heap, ResourceLoader& loader, Ref::Url const& url, Async::CancellationToken ct) {
    Ref::Url resolvedUrl = url;

    // If request’s current URL’s path is the string "blank",
    if (url.scheme == "about" and url.path.str() == "blank") {
        // then return a new response whose status message is `OK`,
        // header list is « (`Content-Type`, `text/html;charset=utf-8`) »
        // and body is the empty byte sequence as a body.
        resolvedUrl = Ref::Url::data("text/html"_mime, {});
    }

    auto response = co_trya$(loader.client().getAsync(resolvedUrl, ct));
    auto document = co_trya$(_loadDocumentAsync(heap, url, response, ct));

    document->styleSheets->add((co_await loader.fetchStylesheetAsync(*document, "bundle://vaev-engine/html.css"_url, Style::Origin::USER_AGENT, ct))
                                   .take("user agent stylesheet not available"));

    document->styleSheets->add((co_await loader.fetchStylesheetAsync(*document, "bundle://vaev-engine/counters.css"_url, Style::Origin::USER_AGENT, ct))
                                   .take("user agent stylesheet not available"));

    if (document->quirkMode == Dom::QuirkMode::YES) {
        logWarn("quirky document, using quirky stylesheet");
        document->styleSheets->add((co_await loader.fetchStylesheetAsync(*document, "bundle://vaev-engine/html-quirk.css"_url, Style::Origin::USER_AGENT, ct))
                                       .take("user agent stylesheet not available"));
    }

    if (document->contentType() == Ref::Uti::PUBLIC_MARKDOWN) {
        document->styleSheets->add((co_await loader.fetchStylesheetAsync(*document, "bundle://vaev-engine/markdown.css"_url, Style::Origin::USER_AGENT, ct))
                                       .take("user agent stylesheet not available"));
    }

    document->styleSheets->add((co_await loader.fetchStylesheetAsync(*document, "bundle://vaev-engine/print.css"_url, Style::Origin::USER_AGENT, ct))
                                   .take("user agent stylesheet not available"));

    document->styleSheets->add((co_await loader.fetchStylesheetAsync(*document, "bundle://vaev-engine/svg.css"_url, Style::Origin::USER_AGENT, ct))
                                   .take("user agent stylesheet not available"));

    document->styleSheets->add((co_await loader.fetchStylesheetAsync(*document, "bundle://vaev-engine/math.css"_url, Style::Origin::USER_AGENT, ct))
                                   .take("user agent stylesheet not available"));

    (void)co_await _fetchResourcesAsync(loader, *document, document, ct);
    (void)co_await _loadFontfacesAsync(loader.client(), *document, ct);

    if (dumpDom)
        logDebugIf(dumpDom, "document tree: {}", document);

    if (dumpStylesheets)
        logDebugIf(dumpStylesheets, "document stylesheets: {}", document->styleSheets);

    co_return Ok(document);
}

} // namespace Vaev::Loader

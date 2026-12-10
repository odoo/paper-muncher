export module Vaev.Engine:dom.element;

import Karm.Core;
import Karm.Gfx;

import :dom.attr;
import :dom.names;
import :dom.node;
import :dom.tokenList;
import :style.counter;

using namespace Karm;

namespace Vaev::Style {
export struct ComputedValues;
} // namespace Vaev::Style

namespace Vaev::Dom {

export struct Document;
export struct Element;
export struct PseudoElement;

// https://drafts.csswg.org/css-pseudo/#CSSPseudoElement-interface
export struct PseudoElement : Tree<PseudoElement> {
    // https://drafts.csswg.org/css-pseudo/#dom-csspseudoelement-type
    static Symbol const BEFORE;
    static Symbol const AFTER;
    static Symbol const MARKER;
    Symbol type;

    // https://drafts.csswg.org/css-pseudo/#dom-csspseudoelement-parent
    Gc::Ptr<Element> parent;

    Opt<Rc<Style::ComputedValues>> _computedValues = NONE;
    Style::CounterSet counters = {};

    PseudoElement(Symbol type, Rc<Style::ComputedValues> computedValues)
        : type(type), _computedValues(Some(computedValues)) {}

    Rc<Style::ComputedValues const> computedValues() const {
        return _computedValues.expect("unstyled pseudo-element");
    }

    // https://drafts.csswg.org/css-pseudo/#dom-csspseudoelement-element
    // https://drafts.csswg.org/selectors-4/#ultimate-originating-element
    Gc::Ref<Element> element() const {
        return parent.upgrade();
    }

    void repr(Io::Emit& e) const {
        e("(pseudo-element {})", type);
    }

    bool operator==(PseudoElement const& other) const {
        return this == &other;
    }
};

Symbol const PseudoElement::BEFORE = "::before"_sym;
Symbol const PseudoElement::AFTER = "::after"_sym;
Symbol const PseudoElement::MARKER = "::marker"_sym;

// https://dom.spec.whatwg.org/#interface-element
export struct Element : Node {
    QualifiedName qualifiedName;
    // NOSPEC: Should be a NamedNodeMap
    Vec<Attr> attributes;
    Opt<Rc<Style::ComputedValues const>> _computedValues;
    TokenList classList;
    Opt<Gfx::Snapshot> imageContent;
    Map<Symbol, Gc::Ref<PseudoElement>> _pseudoElements;
    Style::CounterSet counters;

    u32 pageNumber = 0;

    u32 _elementIndex = 0;
    u32 _elementIndexRev = 0;
    u32 _typeIndex = 0;
    u32 _typeIndexRev = 0;

    // MARK: Node --------------------------------------------------------------

    Element(QualifiedName const& qualifiedName)
        : qualifiedName(qualifiedName) {
    }

    NodeType nodeType() const override {
        return NodeType::ELEMENT;
    }

    bool is(Meta::Id id) const override {
        return id == Meta::idOf<Element>() or PlatformObject::is(id);
    }

    void _repr(Io::Emit& e) const override {
        e(" qualifiedName={}", qualifiedName);
        if (this->attributes.len()) {
            e.indentNewline();
            for (auto const& attr : this->attributes) {
                attr.repr(e);
            }
            e.deindent();
        }
    }

    // MARK: Name --------------------------------------------------------------

    Opt<Symbol> namespaceUri() const {
        return qualifiedName.ns;
    }

    Symbol localName() const {
        return qualifiedName.name;
    }

    // MARK: Attributes --------------------------------------------------------

    Opt<Str> id() const {
        return getAttributeUnqualified("id");
    }

    Opt<Str> style() const {
        return getAttributeUnqualified("style");
    }

    void setAttribute(QualifiedName name, String value) {
        if (name == Html::CLASS_ATTR or name == Svg::CLASS_ATTR) {
            this->classList.clear();
            for (auto class_ : iterSplit(value, ' ')) {
                if (isEmpty(class_))
                    continue;
                this->classList.add(class_);
            }
        }

        for (auto& attr : this->attributes) {
            if (attr.qualifiedName == name) {
                attr = Attr{name, value};
                return;
            }
        }

        this->attributes.emplaceBack(name, value);
    }

    bool hasAttribute(QualifiedName name) const {
        for (auto const& attr : this->attributes) {
            if (attr.qualifiedName == name) {
                return true;
            }
        }
        return false;
    }

    bool hasAttributeUnqualified(Str name) const {
        for (auto const& attr : this->attributes) {
            if (attr.qualifiedName.name == name) {
                return true;
            }
        }
        return false;
    }

    Opt<Str> getAttribute(QualifiedName name) const {
        for (auto const& attr : this->attributes)
            if (attr.qualifiedName == name)
                return Some(attr.value);
        return NONE;
    }

    bool containsStylingAttribute() const {
        return style() or
               hasAttribute(Html::FGCOLOR_ATTR) or
               hasAttribute(Html::BGCOLOR_ATTR) or
               hasAttribute(Html::WIDTH_ATTR) or
               hasAttribute(Html::HEIGHT_ATTR) or
               hasAttribute(Html::SIZE_ATTR);
    }

    Opt<Str> getAttributeUnqualified(Str name) const {
        for (auto const& attr : this->attributes)
            if (attr.qualifiedName.name == name)
                return Some(attr.value);
        return NONE;
    }

    // MARK: Style -------------------------------------------------------------

    Rc<Style::ComputedValues const> computedValues() const {
        return _computedValues.expect("unstyled element");
    }

    // MARK: Content -----------------------------------------------------------

    void getTextContent(StringBuilder& sb) const override {
        for (auto child : iterChildren())
            child->getTextContent(sb);
    }

    // MARK: Element -----------------------------------------------------------

    // https://dom.spec.whatwg.org/#document-element
    bool isDocumentElement() const {
        // The document element of a document is the element whose parent is that document
        auto parent = parentNode();
        return parent and parent->is(Meta::idOf<Document>());
    }

    // https://dom.spec.whatwg.org/#dom-nondocumenttypechildnode-previouselementsibling
    Gc::Ptr<Element> previousElementSibling() const {
        for (auto curr = previousSibling(); curr; curr = curr->previousSibling())
            if (auto el = curr->as<Element>())
                return el;
        return nullptr;
    }

    // https://dom.spec.whatwg.org/#dom-nondocumenttypechildnode-nextelementsibling
    Gc::Ptr<Element> nextElementSibling() const {
        for (auto curr = nextSibling(); curr; curr = curr->nextSibling())
            if (auto el = curr->as<Element>())
                return el;
        return nullptr;
    }

    // MARK: Pseudo Elements ---------------------------------------------------

    void clearPseudoElement() {
        _pseudoElements.clear();
    }

    bool hasPseudoElement(Symbol type) const {
        return _pseudoElements.contains(type);
    }

    void addPseudoElement(Gc::Ref<PseudoElement> pseudoElement) {
        pseudoElement->parent = *this;
        _pseudoElements.put(pseudoElement->type, pseudoElement);
    }

    Opt<Gc::Ref<PseudoElement>> getPseudoElement(Symbol type) const {
        return _pseudoElements.lookup(type);
    }

    // MARK: Sibling counters --------------------------------------------------

    void _ensureSiblingPositions() {
        if (auto parent = parentNode()) {
            if (parent->_childElementPositionsComputedAt == parent->_childrenMutationCounter) {
                return;
            }

            Map<QualifiedName, u32> typeCounts;
            u32 elementCount = 0;

            for (auto el : parent->iterChildrenOfType<Element>()) {
                el->_elementIndex = elementCount++;
                auto& seen = typeCounts.lookupOrPutDefault(el->qualifiedName);
                el->_typeIndex = seen++;
            }

            elementCount = 0;
            typeCounts.clear();

            for (auto el : parent->iterChildrenOfTypeReverse<Element>()) {
                el->_elementIndexRev = elementCount++;
                auto& seen = typeCounts.lookupOrPutDefault(el->qualifiedName);
                el->_typeIndexRev = seen++;
            }

            parent->_childElementPositionsComputedAt = parent->_childrenMutationCounter;
        }
    }

    // https://drafts.csswg.org/selectors/#nth-child-pseudo
    u32 nthChildNumber() {
        _ensureSiblingPositions();
        return _elementIndex + 1;
    }

    // https://drafts.csswg.org/selectors/#nth-last-child-pseudo
    u32 nthLastChildNumber() {
        _ensureSiblingPositions();
        return _elementIndexRev + 1;
    }

    // https://drafts.csswg.org/selectors/#the-nth-of-type-pseudo
    u32 nthOfTypeNumber() {
        _ensureSiblingPositions();
        return _typeIndex + 1;
    }

    // https://drafts.csswg.org/selectors/#the-nth-last-of-type-pseudo
    u32 nthLastOfTypeNumber() {
        _ensureSiblingPositions();
        return _typeIndexRev + 1;
    }
};

export struct OriginatingElement : Union<Gc::Ref<Element>, Gc::Ref<PseudoElement>> {
    using Union::Union;

    Rc<Style::ComputedValues const> computedValues() const {
        return visit([](auto& el) {
            return el->computedValues();
        });
    }

    void repr(Io::Emit& e) const {
        e("{}", static_cast<Union const&>(*this));
    }
};

} // namespace Vaev::Dom

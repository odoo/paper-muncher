module;

#include <karm/macros>
#include <utility>

export module Vaev.Engine:layout.builder;

import Karm.Debug;
import Karm.Gc;
import Karm.Gfx;
import Karm.Logger;

import :dom.element;
import :layout.values;
import :style;
import :style.values;

using namespace Karm::Fmt::Literals;

namespace Vaev::Layout {

static constexpr bool DEBUG_BUILDER = false;

// MARK: Build Prose ----------------------------------------------------------

bool isSegmentBreak(Rune rune) {
    return rune == '\n' or rune == '\r' or rune == '\f' or rune == '\v';
}

// http://drafts.csswg.org/css-text/#white-space-property
static bool _allowsWrap(Style::WhiteSpace whiteSpace) {
    return oneOf(whiteSpace, Keywords::NORMAL, Keywords::PRE_WRAP, Keywords::BREAK_SPACES, Keywords::PRE_LINE);
}

static bool _collapsesWhitespace(Style::WhiteSpace whiteSpace) {
    return oneOf(whiteSpace, Keywords::NORMAL, Keywords::NOWRAP, Keywords::PRE_LINE);
}

static bool _discardsWhitespaceOnlyTextAtContentStart(Style::WhiteSpace whiteSpace) {
    return oneOf(whiteSpace, Keywords::NORMAL, Keywords::NOWRAP);
}

static Gfx::ProseStyle _proseStyleFromStyle(Style::ComputedValues const& style) {
    Gfx::ProseStyle proseStyle{
        .multiline = true,
    };

    style.text->align.visit(
        [&](Meta::Contains<Keywords::Start, Keywords::Left> auto) {
            proseStyle.align = Gfx::TextAlign::LEFT;
        },
        [&](Meta::Contains<Keywords::End, Keywords::Right> auto) {
            proseStyle.align = Gfx::TextAlign::RIGHT;
        },
        [&](Meta::Contains<Keywords::Center, Keywords::VaevBlockCenter> auto) {
            proseStyle.align = Gfx::TextAlign::CENTER;
        },
        [](auto) {
            // FIXME: Implement the rest
        }
    );

    return proseStyle;
}

static Gfx::SpanStyle _spanStyleFromStyle(Style::ComputedValues const& style) {
    // FIXME: Assert bounds at parse time to respect inherits.
    auto usedLineHeight = style.inline_->lineHeight.visit(
        [](Keywords::Normal) -> Opt<Au> {
            return NONE;
        },
        [&](f64 number) -> Opt<Au> {
            if (number < 0)
                return NONE;

            return Some(Au::fromFloatNearest(style.font->size.value() * number));
        },
        [&](Style::Px const& length) -> Opt<Au> {
            auto result = Au::fromFloatNearest(length.value());

            if (result < 0_au)
                return NONE;

            return Some(result);
        }
    );

    return {
        .font = {
            style.fontFace,
            style.font->size.value(),
        },
        .color = Some(style.color),
        // FIXME: Should be done during prose layout
        .marginLeft = Layout::resolve(style.margin->start, 0_au),
        .marginRight = Layout::resolve(style.margin->end, 0_au),
        .lineHeight = usedLineHeight,
        .wordwrap = _allowsWrap(style.text->whiteSpace),
        .collapsibleWhitespace = _collapsesWhitespace(style.text->whiteSpace),
    };
}

void _transformAndAppendRuneToProse(Rc<Gfx::Prose> prose, Rune rune, Style::TextTransform transform) {
    transform.visit(
        [&](Keywords::Uppercase) {
            prose->append(toAsciiUpper(rune));
        },
        [&](Keywords::Lowercase) {
            prose->append(toAsciiLower(rune));
        },
        [&](Keywords::None) {
            prose->append(rune);
        }
    );
}

// https://www.w3.org/TR/css-text-3/#white-space-phase-1
// https://www.w3.org/TR/css-text-3/#white-space-phase-2
void _appendTextToInlineBox(Io::SScan scan, Rc<Style::ComputedValues const> parentStyle, Box& rootInlineBox) {
    auto whitespace = parentStyle->text->whiteSpace;
    bool whiteSpacesAreCollapsible = _collapsesWhitespace(whitespace);

    // A sequence of collapsible spaces at the beginning of a line is removed.
    if (not rootInlineBox.isActive()) {
        if (whitespace == Keywords::PRE_LINE)
            scan.eat(Re::blank());
        else if (whiteSpacesAreCollapsible)
            scan.eat(Re::space());
    }

    while (not scan.ended()) {
        auto rune = scan.next();
        auto prose = rootInlineBox.content.expect<Rc<Gfx::Prose>>();

        if (not isAsciiSpace(rune)) {
            _transformAndAppendRuneToProse(
                prose,
                rune,
                parentStyle->text->transform
            );
            continue;
        }

        // https://www.w3.org/TR/css-text-3/#collapse
        // Preserve pre-line segment breaks. Prose collapses other whitespace
        // across text and inline boundaries.
        if (whiteSpacesAreCollapsible) {
            if (whitespace == Keywords::PRE_LINE and isSegmentBreak(rune)) {
                // A CRLF sequence represents one segment break.
                if (rune == '\r' and not scan.ended() and scan.peek() == '\n')
                    scan.next();
                prose->append('\n');
            } else {
                prose->append(' ');
            }
        } else {
            prose->append(rune);
        }
    }
}

bool _buildText(Str text, Rc<Style::ComputedValues const> parentStyle, Box& rootInlineBox, bool skipIfWhitespace) {
    if (skipIfWhitespace) {
        Io::SScan scan{text};
        scan.eat(Re::space());
        if (scan.ended())
            return false;
    }

    _appendTextToInlineBox(text, parentStyle, rootInlineBox);
    return true;
}

// MARK: Build Block -----------------------------------------------------------

struct BuilderContext {
    enum struct From {
        BLOCK,
        INLINE,
        FLEX,
        TABLE
    };

    From const from;
    Rc<Style::ComputedValues const> const parentComputedValues;
    Box& _parent;
    Opt<Box&> _rootInlineBox;

    // https://www.w3.org/TR/css-inline-3/#model
    void flushRootInlineBoxIntoAnonymousBox() {
        if (not _rootInlineBox or not rootInlineBox().isActive())
            return;

        // The root inline box inherits from its parent block container, but is otherwise unstyleable.
        // HACK: Use we should be using the document's RegisteredPropertySet,
        //       but it's too impractical to string it down to here
        auto computedStyle = Style::defaultRegistry().inheritsComputedValues(*parentComputedValues);
        computedStyle->display = Style::Display{Style::Display::Inside::FLOW, Style::Display::Outside::BLOCK};

        auto newInlineBox = Box::fromInterruptedInlineBox(*_rootInlineBox);
        Box anonymousBox{computedStyle, NONE};
        anonymousBox.content = std::move(_rootInlineBox->content);
        anonymousBox._children = std::move(_rootInlineBox->_children);

        _parent.add(std::move(anonymousBox));
        *_rootInlineBox = std::move(newInlineBox);
    }

    void finalizeParentBoxAndFlushInline() {
        if (not _rootInlineBox or not rootInlineBox().isActive())
            return;

        if (_parent.children()) {
            flushRootInlineBoxIntoAnonymousBox();
            return;
        }

        auto newRootInlineBox = Box::fromInterruptedInlineBox(*_rootInlineBox);
        _parent.content = std::move(_rootInlineBox->content);
        _parent._children = std::move(_rootInlineBox->_children);
        *_rootInlineBox = std::move(newRootInlineBox);
    }

    Rc<Style::ComputedValues const> style() {
        return parentComputedValues;
    }

    void addToParentBox(Box&& box) {
        _parent.add(std::move(box));
    }

    bool hasRootInlineBox() const {
        return _rootInlineBox.has();
    }

    Box& rootInlineBox() {
        if (not _rootInlineBox)
            panic("no root inline box set for the current builder context");
        return *_rootInlineBox;
    }

    void addToInlineRoot(Box&& box) {
        rootInlineBox().add(std::move(box));
    }

    // FIXME: find me a better name
    void startInlineBox(Gfx::SpanStyle spanStyle) {
        rootInlineBox().startInlineBox(spanStyle);
    }

    void endInlineBox() {
        rootInlineBox().endInlineBox();
    }

    Content& content() {
        return _parent.content;
    }

    BuilderContext toBlockContext(Box& parent, Box& rootInlineBox) {
        return {
            From::BLOCK,
            parent.style,
            parent,
            Some(rootInlineBox),
        };
    }

    // NOTE: although all inline elements from FLEX containers are blockified, its less complex to have a
    // rootInlineBox setted for it and then calling `_flushRootInlineBoxIntoAnonymousBox` right after a text is added
    BuilderContext toFlexContext(Box& parent, Box& rootInlineBox) {
        return {
            From::FLEX,
            parent.style,
            parent,
            Some(rootInlineBox),
        };
    }

    BuilderContext toBlockContextWithoutRootInline(Box& parent) {
        return {
            From::BLOCK,
            parent.style,
            parent,
            NONE,
        };
    }

    BuilderContext toInlineContext(Rc<Style::ComputedValues const> parentStyle) {
        return {
            From::INLINE,
            parentStyle,
            _parent,
            _rootInlineBox,
        };
    }

    // https://www.w3.org/TR/css-tables-3/#fixup-algorithm
    // SPEC: All inline elements are wrapped by cell boxes. Thus, only the cell table content will have a inline box
    // set, while other internal table contexts won't have a inline box
    BuilderContext toTableContent(Box& parent) {
        return {
            From::TABLE,
            parent.style,
            parent,
            NONE,
        };
    }

    BuilderContext toTableCellContent(Box& parent, Box& rootInlineBox) {
        return {
            From::TABLE,
            parent.style,
            parent,
            Some(rootInlineBox),
        };
    }
};

static void _buildNode(BuilderContext bc, Gc::Ref<Dom::Node> node);
static void _buildPseudoElement(BuilderContext bc, Gc::Ref<Dom::PseudoElement> pseudoElement);

// MARK: Build void/leaves ---------------------------------------------------------

// https://developer.mozilla.org/en-US/docs/Web/API/Document_Object_Model/Whitespace#how_does_css_process_whitespace/
static void _buildText(BuilderContext bc, Str text, Rc<Style::ComputedValues const> parentStyle) {
    // https://www.w3.org/TR/css-tables-3/#fixup-algorithm
    // TODO: For tables, the default case is to skip whitespace text, but there are some extra checks to be done

    // https://www.w3.org/TR/css-flexbox-1/#flex-items
    // However, if the entire sequence of child text runs contains only white space
    // (i.e. characters that can be affected by the white-space property) it is instead not rendered
    // (just as if its text nodes were display:none).

    bool shouldSkipWhitespace =
        bc.from == BuilderContext::From::TABLE or
        bc.from == BuilderContext::From::FLEX or
        (bc.from == BuilderContext::From::BLOCK and
         _discardsWhitespaceOnlyTextAtContentStart(parentStyle->text->whiteSpace) and
         not bc.rootInlineBox().isActive());

    bool addedNonWhitespace = _buildText(text, parentStyle, bc.rootInlineBox(), shouldSkipWhitespace);

    // https://www.w3.org/TR/css-flexbox-1/#algo-anon-box
    // https://www.w3.org/TR/css-flexbox-1/#flex-items
    // Each in-flow child of a flex container becomes a flex item,
    // and each contiguous sequence of child text runs is wrapped in an anonymous block container flex item.
    // However, if the entire sequence of child text runs contains only white space
    // (i.e. characters that can be affected by the white-space property) it is instead not rendered
    // (just as if its text nodes were display:none).
    if (addedNonWhitespace and bc.from == BuilderContext::From::FLEX) {
        bc.flushRootInlineBoxIntoAnonymousBox();
    }
}

static void _buildImage(BuilderContext bc, Gc::Ref<Dom::Element> el) {
    bc.content() = el->imageContent.expect();
}

static void _buildInputProse(BuilderContext bc, Gc::Ref<Dom::Element> el) {
    Gfx::ProseStyle proseStyle = _proseStyleFromStyle(*el->computedValues());
    Gfx::SpanStyle spanStyle = _spanStyleFromStyle(*el->computedValues());

    auto value = ""s;
    if (el->hasAttribute(Html::VALUE_ATTR))
        value = el->getAttribute(Html::VALUE_ATTR).expect();
    else if (el->hasAttribute(Html::PLACEHOLDER_ATTR))
        value = el->getAttribute(Html::PLACEHOLDER_ATTR).expect();

    auto prose = makeRc<Gfx::Prose>(proseStyle, spanStyle, value);

    // FIXME: we should guarantee that input has no children (not added before nor to add after)
    bc.content() = prose;
}

static void buildBlockFlowFromElement(BuilderContext bc, Gc::Ref<Dom::Element> el);
void buildSVGAggregate(Gc::Ref<Dom::Element> el, Box& group);

void buildSVGElement(Gc::Ref<Dom::Element> el, Box& group) {
    if (el->qualifiedName == Svg::CIRCLE_TAG) {
        group.add(Box{el->computedValues(), SvgShapeElement::CIRCLE, Some(el)});
    } else if (el->qualifiedName == Svg::RECT_TAG) {
        group.add({el->computedValues(), SvgShapeElement::RECT, Some(el)});
    } else if (el->qualifiedName == Svg::PATH_TAG) {
        group.add({el->computedValues(), SvgShapeElement::PATH, Some(el)});
    } else if (el->qualifiedName == Svg::ELLIPSE_TAG) {
        group.add({el->computedValues(), SvgShapeElement::ELLIPSE, Some(el)});
    } else if (el->qualifiedName == Svg::LINE_TAG) {
        group.add({el->computedValues(), SvgShapeElement::LINE, Some(el)});
    } else if (el->qualifiedName == Svg::POLYLINE_TAG) {
        group.add({el->computedValues(), SvgShapeElement::POLYLINE, Some(el)});
    } else if (el->qualifiedName == Svg::POLYGON_TAG) {
        group.add({el->computedValues(), SvgShapeElement::POLYGON, Some(el)});
    } else if (el->qualifiedName == Svg::G_TAG) {
        Box nestedGroup{el->computedValues(), Some(el)};
        buildSVGAggregate(el, nestedGroup);
        group.add(std::move(nestedGroup));
    } else if (el->qualifiedName == Svg::SVG_TAG) {
        Box newSvgRoot{el->computedValues(), Some(el)};
        buildSVGAggregate(el, newSvgRoot);
        group.add(std::move(newSvgRoot));
    } else if (el->qualifiedName == Svg::STYLE_TAG) {
    } else if (el->qualifiedName == Svg::FOREIGN_OBJECT_TAG) {
        Box box{el->computedValues(), Some(el)};
        Box rootInlineBox{
            el->computedValues(),
            makeRc<Gfx::Prose>(_proseStyleFromStyle(*el->computedValues()), _spanStyleFromStyle(*el->computedValues())),
            NONE,
        };

        BuilderContext bc{
            BuilderContext::From::BLOCK,
            el->computedValues(),
            box,
            Some(rootInlineBox),
        };

        buildBlockFlowFromElement(bc, *el);

        group.add(std::move(box));
    } else {
        // TODO
        logWarn("cannot build element into svg tree: {}", el->qualifiedName);
    }
}

void buildSVGAggregate(Gc::Ref<Dom::Element> el, Box& group) {
    for (auto child = el->firstChild(); child; child = child->nextSibling()) {
        if (auto el = child->as<Dom::Element>()) {
            buildSVGElement(*el, group);
        }
        // TODO: process text into svg tree
    }
}

static void _buildVoidElement(BuilderContext bc, Gc::Ref<Dom::Element> el) {
    if (el->qualifiedName == Html::INPUT_TAG) {
        // FIXME: Only support appearance: none for now
        // https://www.w3.org/TR/css-ui-4/#valdef-appearance-none

        auto type = el->getAttribute(Html::TYPE_ATTR).unwrapOr(""s);
        if (type == "hidden") {
            // Don't generate a box
        } else if (type == "radio" or type == "checkbox") {
            // NOTE: The UA may however give them a different look and feel
            //       as long as it remains possible to operate the widget.
            // https://www.w3.org/TR/css-ui-4/#appearance-semantics

            Math::Rectf rect = {14, 14};
            Math::Radiif radii = type == "checkbox" ? 2 : 99;
            Gfx::Snapshot::Recorder snapshot{rect.size().cast<isize>()};

            snapshot.fillStyle(Gfx::WHITE);
            snapshot.fill(rect, radii);
            Gfx::Borders{
                .radii = radii,
                .widths = 1,
                .fills = {
                    Gfx::BLACK,
                    Gfx::BLACK,
                    Gfx::BLACK,
                    Gfx::BLACK,
                },
                .styles = {
                    Gfx::BorderStyle::SOLID,
                    Gfx::BorderStyle::SOLID,
                    Gfx::BorderStyle::SOLID,
                    Gfx::BorderStyle::SOLID,
                },
            }
                .paint(snapshot, rect);

            bool checked = el->hasAttribute(Html::CHECKED_ATTR) or el->getAttribute(Html::VALUE_ATTR).unwrapOr(""s) == "on";

            if (checked) {
                snapshot.fillStyle(Gfx::BLUE500);
                snapshot.fill(rect.shrink(2), radii);
            }

            bc.content() = snapshot.finalize();
        } else {
            _buildInputProse(bc, el);
        }
    } else if (el->qualifiedName == Html::IMG_TAG) {
        _buildImage(bc, el);
    }
}

// NOTE: When inlines, <svg> and <img> should not be treated as inline-flow (<span>) and should thus be inside a strut,
// that is, should be inline-block, where we always create a box to wrap around.
// These els are special cases since all other els can take whichever display is set in their style. However, for these
// els, an internal display value will never be valid. This relates to a somewhat "replaced" property from these
// elements, but <img> is replaced whereas <svg> per se is not.
bool _alwaysInlineBlock(Gc::Ref<Dom::Element> el) {
    return el->qualifiedName == Html::IMG_TAG or el->qualifiedName == Svg::SVG_TAG;
}

// MARK: Build flow -------------------------------------------------------------------------------

static void _buildChildren(BuilderContext bc, Gc::Ref<Dom::Node> parent);

static void createAndBuildInlineFlowfromElement(BuilderContext bc, Rc<Style::ComputedValues const> style, Gc::Ref<Dom::Element> el) {
    if (el->qualifiedName == Html::BR_TAG) {
        bc.flushRootInlineBoxIntoAnonymousBox();
        return;
    }

    if (Html::isVoidElement(el->qualifiedName)) {
        _buildVoidElement(bc, el);
        return;
    }

    auto spanStyle = _spanStyleFromStyle(*style);

    bc.startInlineBox(spanStyle);
    _buildChildren(bc.toInlineContext(style), el);
    bc.endInlineBox();
}

static void buildBlockFlowFromElement(BuilderContext bc, Gc::Ref<Dom::Element> el) {
    if (el->qualifiedName == Html::BR_TAG) {
        // do nothing
    } else if (el->qualifiedName == Svg::SVG_TAG) {
        buildSVGAggregate(el, bc._parent);
    } else if (Html::isVoidElement(el->qualifiedName)) {
        _buildVoidElement(bc, el);
    } else {
        _buildChildren(bc, el);
    }
    bc.finalizeParentBoxAndFlushInline();
}

static Box createAndBuildBoxFromElement(BuilderContext bc, Rc<Style::ComputedValues const> style, Gc::Ref<Dom::Element> el, Style::Display display) {
    Box box = {style, Some(el)};
    Box rootInlineBox = {
        style,
        makeRc<Gfx::Prose>(
            _proseStyleFromStyle(*style),
            _spanStyleFromStyle(*style)
        ),
        NONE,
    };

    auto newBc = display == Style::Display::Inside::FLEX
                     ? bc.toFlexContext(box, rootInlineBox)
                     : bc.toBlockContext(box, rootInlineBox);

    buildBlockFlowFromElement(newBc, el);

    return box;
}

// MARK: Build Table -----------------------------------------------------------

static void _buildTableInternal(BuilderContext bc, Gc::Ref<Dom::Element> el, Rc<Style::ComputedValues const> style, Style::Display display);

struct AnonymousTableBoxWrapper {
    Opt<Box> rowBox, cellBox;
    Opt<Box> rootInlineBoxForCell;

    BuilderContext& bc;

    AnonymousTableBoxWrapper(BuilderContext& bc) : bc(bc) {}

    void createRowIfNone(Style::RegisteredPropertySet& registeredPropertySet, Rc<Style::ComputedValues const> style) {
        if (rowBox)
            return;

        auto rowStyle = registeredPropertySet.inheritsComputedValues(*style);
        rowStyle->display = Style::Display::Internal::TABLE_ROW;
        rowBox = Some(Box{rowStyle, NONE});
    }

    void createCellIfNone(Style::RegisteredPropertySet& registeredPropertySet, Rc<Style::ComputedValues const> style) {
        if (cellBox)
            return;

        auto cellStyle = registeredPropertySet.inheritsComputedValues(*style);
        cellStyle->display = Style::Display::Internal::TABLE_CELL;

        cellBox = Some(Box{cellStyle, NONE});
        rootInlineBoxForCell = Some(Box{
            style,
            makeRc<Gfx::Prose>(_proseStyleFromStyle(*style), _spanStyleFromStyle(*style)),
            NONE,
        });
    }

    void finalizeAndResetCell() {
        if (not cellBox)
            return;

        cellBuilderContext().finalizeParentBoxAndFlushInline();
        if (cellBox->content != NONE or cellBox->children().len()) {
            if (rowBox)
                bc.toTableContent(*rowBox).addToParentBox(std::move(*cellBox));
            else
                bc.addToParentBox(std::move(*cellBox));
        }

        cellBox = NONE;
    }

    void finalizeAndResetRow() {
        if (not rowBox)
            return;

        if (rowBox->content != NONE or rowBox->children().len())
            bc.addToParentBox(std::move(*rowBox));

        rowBox = NONE;
    }

    BuilderContext cellBuilderContext() {
        return bc.toTableCellContent(*cellBox, *rootInlineBoxForCell);
    }

    BuilderContext rowBuilderContext() {
        return bc.toTableContent(*rowBox);
    }
};

static void _buildNodeWrappedByCell(BuilderContext cellBuilderContext, Gc::Ref<Dom::Element> wrappedEl) {
    _buildNode(cellBuilderContext, *wrappedEl);
}

static void _buildCell(BuilderContext rowBuilderContext, Gc::Ref<Dom::Element> cellEl) {
    _buildNode(rowBuilderContext, *cellEl);
}

static void _buildTableChildrenWhileWrappingIntoAnonymousBox(BuilderContext bc, Gc::Ref<Dom::Element> parentEl, Rc<Style::ComputedValues const> style, bool skipCaption, auto predForAccepted) {
    AnonymousTableBoxWrapper anonTableWrapper{bc};
    auto& registeredPropertySet = parentEl->ownerDocument()->registeredPropertySet;

    for (auto child = parentEl->firstChild(); child; child = child->nextSibling()) {
        if (auto childEL = child->as<Dom::Element>()) {
            auto childStyle = childEL->computedValues();
            auto display = childStyle->display;

            if (skipCaption and display == Style::Display::Internal::TABLE_CAPTION)
                continue;

            if (predForAccepted(display)) {
                anonTableWrapper.finalizeAndResetCell();
                anonTableWrapper.finalizeAndResetRow();

                if (display == Style::Display::Internal::TABLE_CELL) {
                    _buildCell(bc, *childEL);
                } else {
                    _buildTableInternal(bc, *childEL, childStyle, display);
                }
            } else {
                // Unexpected display type for children, it will be wrapped by anonymous box
                // First dispatching based on the parent's display type
                if (bc.parentComputedValues->display == Style::Display::Internal::TABLE_ROW) {
                    anonTableWrapper.createCellIfNone(registeredPropertySet, style);
                    _buildNodeWrappedByCell(anonTableWrapper.cellBuilderContext(), *childEL);
                } else {
                    if (display == Style::Display::Internal::TABLE_CELL) {
                        anonTableWrapper.finalizeAndResetCell();
                        anonTableWrapper.createRowIfNone(registeredPropertySet, style);

                        _buildCell(anonTableWrapper.rowBuilderContext(), *childEL);
                    } else {
                        anonTableWrapper.createRowIfNone(registeredPropertySet, style);
                        anonTableWrapper.createCellIfNone(registeredPropertySet, style);

                        _buildNodeWrappedByCell(anonTableWrapper.cellBuilderContext(), *childEL);
                    }
                }
            }
        } else if (auto text = child->as<Dom::Text>()) {
            if (bc.parentComputedValues->display != Style::Display::Internal::TABLE_ROW)
                anonTableWrapper.createRowIfNone(registeredPropertySet, style);
            anonTableWrapper.createCellIfNone(registeredPropertySet, style);
            _buildText(anonTableWrapper.cellBuilderContext(), text->data(), style);
        }
    }

    anonTableWrapper.finalizeAndResetCell();
    anonTableWrapper.finalizeAndResetRow();
}

// https://www.w3.org/TR/css-tables-3/#fixup-algorithm
static void _buildTableInternal(BuilderContext bc, Gc::Ref<Dom::Element> el, Rc<Style::ComputedValues const> style, Style::Display display) {
    Box tableInternalBox = {style, Some(el)};

    switch (display.internal()) {
    case Style::Display::Internal::TABLE_HEADER_GROUP:
    case Style::Display::Internal::TABLE_FOOTER_GROUP:
    case Style::Display::Internal::TABLE_ROW_GROUP: {
        // An anonymous table-row box must be generated around each sequence of consecutive children of a
        // table-row-group box which are not table-row boxes.
        _buildTableChildrenWhileWrappingIntoAnonymousBox(bc.toTableContent(tableInternalBox), el, style, false, [](Style::Display const& display) {
            return display == Style::Display::Internal::TABLE_ROW;
        });
        break;
    }
    case Style::Display::Internal::TABLE_COLUMN_GROUP: {
        // "Children of a table-column-group which are not a table-column." should be discarded
        for (auto child = el->firstChild(); child; child = child->nextSibling()) {
            if (auto el = child->as<Dom::Element>()) {
                auto childStyle = el->computedValues();
                if (childStyle->display != Style::Display::Internal::TABLE_COLUMN)
                    continue;
                _buildTableInternal(bc.toTableContent(tableInternalBox), *el, childStyle, display);
            }
        }
        break;
    }
    case Style::Display::Internal::TABLE_ROW: {
        // An anonymous table-cell box must be generated around each sequence of consecutive children of a
        // table-row box which are not table-cell boxes.
        _buildTableChildrenWhileWrappingIntoAnonymousBox(bc.toTableContent(tableInternalBox), el, style, false, [](Style::Display const& display) {
            return display == Style::Display::Internal::TABLE_CELL;
        });
        break;
    }
    case Style::Display::Internal::TABLE_COLUMN: {
        // "Children of a table-column." should be discarded
        // do nothing
        break;
    }
    case Style::Display::Internal::TABLE_BOX:
    case Style::Display::Internal::TABLE_CAPTION:
    case Style::Display::Internal::TABLE_CELL: {
        logWarn("table internal display in wrong flow");
        return;
    }
    default:
        logWarn("non-table internal display in wrong flow");
        return;
    }

    bc.addToParentBox(std::move(tableInternalBox));
}

static void _buildTableBox(BuilderContext tableWrapperBc, Gc::Ref<Dom::Element> el, Rc<Style::ComputedValues const> tableBoxStyle) {
    auto searchAndBuildCaption = [&]() {
        for (auto child = el->firstChild(); child; child = child->nextSibling()) {
            if (auto childEl = child->as<Dom::Element>()) {
                auto childStyle = childEl->computedValues();
                if (childStyle->display != Style::Display::Internal::TABLE_CAPTION)
                    continue;
                _buildNode(tableWrapperBc, *childEl);
            }
        }
    };

    Box tableBox = {tableBoxStyle, Some(el)};

    bool captionsOnTop = tableBoxStyle->table->captionSide == Keywords::TOP;
    if (captionsOnTop) {
        searchAndBuildCaption();
    }

    if (auto before = el->getPseudoElement(Dom::PseudoElement::BEFORE)) {
        _buildPseudoElement(tableWrapperBc, before.expect());
    }

    // An anonymous table-row box must be generated around each sequence of consecutive children of a table-root
    // box which are not proper table child boxes.
    _buildTableChildrenWhileWrappingIntoAnonymousBox(tableWrapperBc.toTableContent(tableBox), *el, tableBoxStyle, true, [](Style::Display const& display) {
        return display.isProperTableChild();
    });
    tableWrapperBc.addToParentBox(std::move(tableBox));

    if (not captionsOnTop) {
        searchAndBuildCaption();
    }

    if (auto before = el->getPseudoElement(Dom::PseudoElement::AFTER)) {
        _buildPseudoElement(tableWrapperBc, before.expect());
    }
}

static Box _createTableWrapperAndBuildTable(BuilderContext bc, Rc<Style::ComputedValues const> tableStyle, Gc::Ref<Dom::Element> tableBoxEl) {
    // The computed values of properties 'position', 'float', 'margin-*', 'top',
    // 'right', 'bottom', and 'left' on the table element are used on the table
    // wrapper box and not the table box; all other values of non-inheritable
    // properties are used on the table box and not the table wrapper box.
    // https://www.w3.org/TR/CSS22/tables.html#model
    auto& registeredPropertySet = tableBoxEl->ownerDocument()->registeredPropertySet;

    auto wrapperStyle = registeredPropertySet.initialComputedValues();
    wrapperStyle->display = tableStyle->display;

    wrapperStyle->margin = tableStyle->margin;
    wrapperStyle->position = tableStyle->position;
    wrapperStyle->float_ = tableStyle->float_;
    // NOTE: 'clear' applies to block-level boxes, and the table wrapper box is the block-level box of the table.
    wrapperStyle->clear = tableStyle->clear;
    wrapperStyle->insets = tableStyle->insets;

    Box wrapper = {wrapperStyle, Some(tableBoxEl)};

    // SPEC: The table wrapper box establishes a block formatting context.
    auto innerStyle = makeRc<Style::ComputedValues>(*tableStyle);

    auto initial = registeredPropertySet.initialComputedValues();
    innerStyle->display = Style::Display::Internal::TABLE_BOX;
    innerStyle->margin = initial->margin;
    innerStyle->position = initial->position;
    innerStyle->float_ = initial->float_;
    innerStyle->insets = initial->insets;

    _buildTableBox(bc.toBlockContextWithoutRootInline(wrapper), tableBoxEl, innerStyle);

    return wrapper;
}

// MARK: Dispatch based on outside role -------------------------------------------------------------------------------

// https://www.w3.org/TR/css-display-3/#outer-role
static void _innerDisplayDispatchCreationOfBlockLevelBox(BuilderContext bc, Gc::Ref<Dom::Element> el, Rc<Style::ComputedValues const> style, Style::Display display) {
    if (display == Style::Display::Inside::TABLE) {
        auto wrapper = _createTableWrapperAndBuildTable(bc, style, el);
        bc.addToParentBox(std::move(wrapper));
    } else {
        // NOTE: FLOW-ROOT, FLEX and fallback
        auto box = createAndBuildBoxFromElement(bc, style, el, display);
        bc.addToParentBox(std::move(box));
    }
}

// https://www.w3.org/TR/css-display-3/#outer-role
static void _innerDisplayDispatchCreationOfInlineLevelBox(BuilderContext bc, Gc::Ref<Dom::Element> el, Rc<Style::ComputedValues const> style, Style::Display display) {
    if (display == Style::Display::Inside::TABLE) {
        auto wrapper = _createTableWrapperAndBuildTable(bc, style, el);
        bc.addToInlineRoot(std::move(wrapper));
    } else {
        // NOTE: FLOW, FLOW-ROOT, FLEX and fallback
        auto box = createAndBuildBoxFromElement(bc, style, el, display);
        bc.addToInlineRoot(std::move(box));
    }
}

// MARK: Dispatching from Node to builder based on outside role ------------------------------------------------------

static void _buildChildren(BuilderContext bc, Gc::Ref<Dom::Node> parent) {
    auto el = parent->as<Dom::Element>();
    if (el->computedValues()->display == Style::Display::Item::YES) {
        if (auto marker = el ? el->getPseudoElement(Dom::PseudoElement::MARKER) : NONE) {
            _buildPseudoElement(bc, marker.expect());
        }
    }

    if (auto before = el ? el->getPseudoElement(Dom::PseudoElement::BEFORE) : NONE) {
        _buildPseudoElement(bc, before.expect());
    }

    for (auto child = parent->firstChild(); child; child = child->nextSibling()) {
        _buildNode(bc, *child);
    }

    if (auto after = el ? el->getPseudoElement(Dom::PseudoElement::AFTER) : NONE) {
        _buildPseudoElement(bc, after.expect());
    }
}

static void _buildChildBoxDisplay(BuilderContext bc, Gc::Ref<Dom::Node> node, Style::Display display) {
    if (display == Style::Display::NONE)
        return;

    // Style::Display::CONTENTS
    _buildChildren(bc, node);
}

// https://www.w3.org/TR/css-display-3/#layout-specific-display
static void _buildChildInternalDisplay(BuilderContext bc, Gc::Ref<Dom::Element> child, Rc<Style::ComputedValues const> childStyle) {
    // FIXME: We should create wrapping boxes related to table or ruby, following the FC specification. However, for now,
    // we just wrap it in a single box.
    _innerDisplayDispatchCreationOfBlockLevelBox(bc, child, childStyle, childStyle->display);
}

static void _buildChildDefaultDisplay(BuilderContext bc, Gc::Ref<Dom::Element> child, Rc<Style::ComputedValues const> childStyle, Style::Display display) {
    if (bc.from == BuilderContext::From::FLEX) {
        display = childStyle->display.blockify();
        _innerDisplayDispatchCreationOfBlockLevelBox(bc, child, childStyle, display);
        return;
    }

    if (childStyle->float_ != Keywords::NONE) {
        // NOSPEC: A float that follows inline content stays an atomic inline-level box, so it can be placed on the
        //         line where it appears. Otherwise, it is a block-level box of its block container.
        if (bc.hasRootInlineBox() and bc.rootInlineBox().isActive()) {
            _innerDisplayDispatchCreationOfInlineLevelBox(bc, child, childStyle, display);
        } else {
            bc.flushRootInlineBoxIntoAnonymousBox();
            _innerDisplayDispatchCreationOfBlockLevelBox(bc, child, childStyle, display);
        }
        return;
    }

    // NOTE: Flow for From::BLOCK and From::INLINE
    if (display == Style::Display::Outside::BLOCK) {
        bc.flushRootInlineBoxIntoAnonymousBox();
        _innerDisplayDispatchCreationOfBlockLevelBox(bc, child, childStyle, display);
    } else {
        // NOTE: <img> and <svg>, for example, should always be treated as inline-block instead of inline-flow (spans)
        if (_alwaysInlineBlock(child) or display != Style::Display::Inside::FLOW)
            _innerDisplayDispatchCreationOfInlineLevelBox(bc, child, childStyle, display);
        else
            createAndBuildInlineFlowfromElement(bc, childStyle, child);
    }
}

// https://www.w3.org/TR/css-display-3/#box-generation
static void _buildNode(BuilderContext bc, Gc::Ref<Dom::Node> node) {
    logDebugIf(DEBUG_BUILDER, "building node {} at context {}", node, bc.from);
    if (auto el = node->as<Dom::Element>()) {
        auto childStyle = el->computedValues();
        auto display = childStyle->display;

        if (display.type() == Style::Display::Type::BOX) {
            _buildChildBoxDisplay(bc, *el, display);
        } else if (display.type() == Style::Display::Type::INTERNAL) {
            _buildChildInternalDisplay(bc, *el, childStyle);
        } else {
            _buildChildDefaultDisplay(bc, *el, childStyle, display);
        }
    } else if (auto text = node->as<Dom::Text>()) {
        _buildText(bc, text->data(), bc.parentComputedValues);
    }
}

// FIXME: Dubious at best.
export Box _buildBlockPseudoElement(Gc::Ref<Dom::PseudoElement> el) {
    auto style = el->computedValues();
    return {style, Some(el)};
}

static void _buildPseudoElement(BuilderContext bc, Gc::Ref<Dom::PseudoElement> pseudoElement) {
    auto style = pseudoElement->computedValues();
    auto display = style->display;
    auto listStyleType = pseudoElement->element()->computedValues()->list->type;

    if (display == Style::Display::NONE)
        return;

    bool isBeforeOrAfter = (pseudoElement->type == Dom::PseudoElement::BEFORE or pseudoElement->type == Dom::PseudoElement::AFTER);
    if (isBeforeOrAfter and (style->content.is<Keywords::Normal>() or style->content.is<Keywords::None>()))
        return;

    if (pseudoElement->type == Dom::PseudoElement::MARKER and listStyleType == Keywords::NONE)
        return;

    auto generateInnerContent = [&](BuilderContext& innerBc) {
        if (pseudoElement->type == Dom::PseudoElement::MARKER and style->content.is<Keywords::Normal>()) {
            String marker = ""s;
            if (listStyleType == Style::CustomIdent{"disc"_sym}) {
                marker = "\u2022"s;
            } else if (listStyleType == Style::CustomIdent{"circle"_sym}) {
                marker = "\u25E6"s;
            } else if (listStyleType == Style::CustomIdent{"square"_sym}) {
                marker = "\u25AA"s;
            } else if (listStyleType == Style::CustomIdent{"decimal"_sym}) {
                auto value =
                    pseudoElement->element()->counters.innerMostValue(Style::CustomIdent{"list-item"_sym});
                marker = Io::format("{}.", value);
            }
            _buildText(innerBc, marker.str(), style);
        } else if (auto list = style->content.is<Style::ContentList>()) {
            for (auto const& item : *list) {
                item.visit(
                    [&](String const& string) {
                        _buildText(innerBc, string, style);
                    },
                    [&](Style::CounterFunc const& counter) {
                        auto value = pseudoElement->element()->counters.innerMostValue(counter.name);
                        _buildText(innerBc, Io::toStr(value).str(), style);
                    },
                    [](auto const&) {
                    }
                );
            }
        }
    };

    // https://www.w3.org/TR/css-lists-3/#list-style-position-outside
    bool isOutsideMarker =
        pseudoElement->type == Dom::PseudoElement::MARKER and
        pseudoElement->element()->computedValues()->list->position == Keywords::OUTSIDE;

    if (bc.hasRootInlineBox() and oneOf(display, Style::Display::INLINE, Style::Display::CONTENTS) and not isOutsideMarker) {
        bc.startInlineBox(_spanStyleFromStyle(*style));
        generateInnerContent(bc);
        bc.endInlineBox();
    } else {
        bc.flushRootInlineBoxIntoAnonymousBox();
        Box pseudoBox = {style, Some(pseudoElement)};

        auto proseStyle = _proseStyleFromStyle(*style);
        auto spanStyle = _spanStyleFromStyle(*style);

        Box pseudoBoxInlineBox = {
            style,
            makeRc<Gfx::Prose>(proseStyle, spanStyle),
            NONE,
        };

        BuilderContext pseudoBc = (display == Style::Display::Inside::FLEX)
                                      ? bc.toFlexContext(pseudoBox, pseudoBoxInlineBox)
                                      : bc.toBlockContext(pseudoBox, pseudoBoxInlineBox);

        pseudoBc.startInlineBox(spanStyle);
        generateInnerContent(pseudoBc);
        pseudoBc.endInlineBox();

        pseudoBc.finalizeParentBoxAndFlushInline();
        bc.addToParentBox(std::move(pseudoBox));
    }
}

// MARK: Entry points -----------------------------------------------------------------

static auto dumpBoxes = Debug::Flag::debug("web-boxes"s, "Dump the constructed boxes"s);

export Box buildElement(Gc::Ref<Dom::Element> elt) {
    Box box = {
        elt->computedValues(),
        Some(elt),
    };
    Box rootInlineBox = {
        elt->computedValues(),
        makeRc<Gfx::Prose>(
            _proseStyleFromStyle(*elt->computedValues()),
            _spanStyleFromStyle(*elt->computedValues())
        ),
        NONE,
    };

    BuilderContext bc{
        BuilderContext::From::BLOCK,
        elt->computedValues(),
        box,
        Some(rootInlineBox),
    };
    buildBlockFlowFromElement(bc, *elt);
    return box;
}

export Box buildElement(Dom::OriginatingElement& el) {
    if (auto pseudoElement = el.is<Gc::Ref<Dom::PseudoElement>>()) {
        return _buildBlockPseudoElement(*pseudoElement);
    }

    return buildElement(el.expect<Gc::Ref<Dom::Element>>());
}

// FIXME: Ugly special case, doesn't process whitespaces correctly, remove asap !
export Box buildElement(Gc::Ref<Dom::PseudoElement> el, usize pageNumber, RunningPositionMap& runningPos) {
    auto style = el->computedValues();
    auto proseStyle = _proseStyleFromStyle(*style);
    auto spanStyle = _spanStyleFromStyle(*style);

    return style->content.visit(
        [&](Style::ContentList const& list) {
            auto prose = makeRc<Gfx::Prose>(proseStyle, spanStyle);
            for (auto const& item : list) {
                item.visit(
                    [&](String const& string) {
                        prose->append(string);
                    },
                    [&](Style::CounterFunc const& counter) {
                        if (counter.name == Style::CustomIdent{"page"_sym}) {
                            // FIXME: Special case for the page counter for now, remove this once we figure out the pseudo element tree for page margins
                            prose->append(Io::toStr(pageNumber).str());
                        } else {
                            auto maybeCounter = el->counters.innerMost(counter.name).v0;
                            prose->append("{}"_f(maybeCounter ? maybeCounter->value : 0).str());
                        }
                    },
                    [](auto const&) {
                    }
                );
            }

            return Box{style, prose, Some(el)};
        },
        [&](Style::ElementFunc const& elt) {
            if (auto infos = runningPos.match(elt, pageNumber)) {
                Box box = buildElement(infos.expect().element);
                box.forceStaticPosition = true;
                return box;
            } else {
                return Box{style, Some(el)};
            }
        },
        [&](auto const&) {
            return Box{style, Some(el)};
        }
    );
}

export Box buildDocument(Gc::Ref<Dom::Document> doc) {
    auto el = doc->documentElement();
    if (!el)
        return {doc->registeredPropertySet.initialComputedValues(), NONE};
    auto root = buildElement(el.upgrade());

    logDebugIf(dumpBoxes, "boxes: {}", root);

    return root;
}

} // namespace Vaev::Layout

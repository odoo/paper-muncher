export module Vaev.Engine:layout.svg;

import Karm.Core;
import Karm.Math;

import :dom.names;
import :layout.base;
import :style;
import :style.props.base;
import :style.values;

using namespace Karm;

namespace Vaev::Layout {

Au normalizedDiagonal(Vec2Au relativeTo) {
    return Au{
        Math::sqrt(f64{(relativeTo.x.cast<f64>() * relativeTo.x.cast<f64>()) + (relativeTo.y.cast<f64>() * relativeTo.y.cast<f64>())}) / Math::sqrt(2.0)
    };
}

// MARK: Root ----------------------------------------------------------------------------

struct SvgFormatingContext : FormatingContext {
    // https://svgwg.org/svg2-draft/coords.html#SizingSVGInCSS
    Opt<f64> intrinsicAspectRatio(Opt<Style::SvgViewBox> const& vb, Style::Size const& width, Style::Size const& height) {
        // 1. If the width and height sizing properties on the ‘svg’ element are both absolute values:
        auto absolute = [](Style::Size const& size) -> Opt<Style::Px> {
            if (auto pp = size.is<Style::PxPercent>())
                return pp->is<Style::Px>();
            return NONE;
        };
        if (auto w = absolute(width), h = absolute(height); w and h)
            return Some(w->value() / h->value());

        // 2. If an SVG View is active:
        // TODO

        // 3. If the ‘viewBox’ on the ‘svg’ element is correctly specified:
        if (vb)
            return Some((f64)vb->width / vb->height);

        return NONE;
    }

    Vec2Au _resolvePercentageRelative(Opt<Style::SvgViewBox> const& viewbox, Math::Trans2f transform, RectAu boundingBox) {
        // https://svgwg.org/svg2-draft/coords.html#Units
        // SPEC: For <percentage> values that are defined to be relative to the size of SVG viewport:
        // the value to use must be the percentage, in user units, of the * parameter of the ‘viewBox’ applied to that
        // viewport. If no ‘viewBox’ is specified, then the value to use must be the percentage, in user units, of the
        // * of the SVG viewport.
        return viewbox
                   ? Vec2Au{Au{viewbox->width}, Au{viewbox->height}}
                   : transform.inverse().applyVector(boundingBox.size().cast<f64>()).cast<Au>();
    }

    // https://svgwg.org/svg2-draft/paths.html
    static Math::Path _resolveShape(Style::ComputedValues const& style) {
        if (auto d = style.svg->d.is<String>())
            return Math::Path::fromSvg(*d);
        return Math::Path{};
    }

    static RectAu _resolveRectangle(Style::ComputedValues const& style, Vec2Au const& relativeTo) {
        return {
            Layout::resolve(style.svg->x, relativeTo.x),
            Layout::resolve(style.svg->y, relativeTo.y),
            Layout::resolve(style.sizing->width.is<Style::PxPercent>().unwrapOr(Style::Percent{100}), relativeTo.x),
            Layout::resolve(style.sizing->height.is<Style::PxPercent>().unwrapOr(Style::Percent{100}), relativeTo.y),
        };
    }

    static EllipseAu _resolveCircle(Style::ComputedValues const& style, Vec2Au const& relativeTo) {
        return {
            Vaev::Layout::resolve(style.svg->cx, relativeTo.x),
            Vaev::Layout::resolve(style.svg->cy, relativeTo.y),
            Vaev::Layout::resolve(style.svg->r, relativeTo.x),
        };
    }

    // https://svgwg.org/svg2-draft/shapes.html#EllipseElement
    static EllipseAu _resolveEllipse(Style::ComputedValues const& style, Vec2Au const& relativeTo) {
        Opt<Au> rx = NONE;
        Opt<Au> ry = NONE;

        if (auto v = style.svg->rx.is<Style::PxPercent>())
            rx = Some(Layout::resolve(*v, relativeTo.x));

        if (auto v = style.svg->ry.is<Style::PxPercent>())
            ry = Some(Layout::resolve(*v, relativeTo.y));

        // A computed value of zero for either dimension, or a computed value of auto for both dimensions, disables
        // rendering of the element.
        if ((rx and *rx == 0_au) or (ry and *ry == 0_au) or (not rx and not ry))
            return {};

        // An auto value for either rx or ry is converted to a used value, following the rules given above for
        // rectangles (but without any clamping based on width or height).
        if (not rx)
            rx = ry;
        if (not ry)
            ry = rx;

        return {
            Layout::resolve(style.svg->cx, relativeTo.x),
            Layout::resolve(style.svg->cy, relativeTo.y),
            rx.expect(),
            ry.expect(),
        };
    }

    // https://svgwg.org/svg2-draft/shapes.html#LineElement
    static Math::Path _resolveLine(Box const& box, Vec2Au const& relativeTo) {
        auto el = box.origin->expect<Gc::Ref<Dom::Element>>();

        // FIXME: Only font-relative units can be resolved here, root and viewport relative units resolve to zero.
        Style::ComputationContext cx{};
        cx.populateUsingOwnComputedValues(*box.style);

        // FIXME: Trailing content is ignored instead of making the value invalid.
        auto coord = [&](Dom::QualifiedName name, Au relative) -> f64 {
            auto value = Css::parseValue<Union<Css::Number, Css::LengthPercentage>>(el->getAttribute(name).unwrapOr("0"s));
            if (not value)
                return 0;
            return value.take().visit(
                [](Css::Number const& number) {
                    return Style::computeValue(number);
                },
                [&](Css::LengthPercentage const& length) {
                    return Layout::resolve(Style::computeValue(length, cx), relative).cast<f64>();
                }
            );
        };

        Math::Path path;

        // - perform an absolute moveto operation to absolute location (x1,y1)
        path.moveTo({coord(Svg::X1_ATTR, relativeTo.x), coord(Svg::Y1_ATTR, relativeTo.y)});

        // - perform an absolute lineto operation to absolute location (x2,y2)
        path.lineTo({coord(Svg::X2_ATTR, relativeTo.x), coord(Svg::Y2_ATTR, relativeTo.y)});

        return path;
    }

    // https://svgwg.org/svg2-draft/shapes.html#PolylineElement
    // https://svgwg.org/svg2-draft/shapes.html#PolygonElement
    static Math::Path _resolvePoly(Box const& box, bool closed) {
        auto el = box.origin->expect<Gc::Ref<Dom::Element>>();
        auto points = el->getAttribute(Svg::POINTS_ATTR).unwrapOr(""s);
        return Math::Path::fromSvg(closed ? Io::format("M{}z", points) : Io::format("M{}", points));
    }

    static void _commitShape(Box& box, FragmentBuilder& fragBuilder, Vec2Au relativeTo) {
        Au resolvedStrokeWidth = Vaev::Layout::resolve(box.style->svgPaint->strokeWidth, normalizedDiagonal(relativeTo));
        auto shape = box.content.expect<SvgShapeElement>();

        switch (shape) {
        case SvgShapeElement::RECT:
            fragBuilder.addChildIfAny(
                Some(makeRc<SvgShapeFragment>(box, _resolveRectangle(*box.style, relativeTo), resolvedStrokeWidth))
            );
            break;

        case SvgShapeElement::CIRCLE:
            fragBuilder.addChildIfAny(
                Some(makeRc<SvgShapeFragment>(box, _resolveCircle(*box.style, relativeTo), resolvedStrokeWidth))
            );
            break;

        case SvgShapeElement::PATH:
            fragBuilder.addChildIfAny(
                Some(makeRc<SvgShapeFragment>(box, _resolveShape(*box.style), resolvedStrokeWidth))
            );
            break;

        case SvgShapeElement::ELLIPSE:
            fragBuilder.addChildIfAny(
                Some(makeRc<SvgShapeFragment>(box, _resolveEllipse(*box.style, relativeTo), resolvedStrokeWidth))
            );
            break;

        case SvgShapeElement::LINE:
            fragBuilder.addChildIfAny(
                Some(makeRc<SvgShapeFragment>(box, _resolveLine(box, relativeTo), resolvedStrokeWidth))
            );
            break;

        case SvgShapeElement::POLYLINE:
            fragBuilder.addChildIfAny(
                Some(makeRc<SvgShapeFragment>(box, _resolvePoly(box, false), resolvedStrokeWidth))
            );
            break;

        case SvgShapeElement::POLYGON:
            fragBuilder.addChildIfAny(
                Some(makeRc<SvgShapeFragment>(box, _resolvePoly(box, true), resolvedStrokeWidth))
            );
            break;

        default:
            unreachable();
        }
    }

    void _commitElement(Input const& input, Box& box, FragmentBuilder& fragBuilder, Vec2Au resolveTo) {
        if (box.content.is<SvgShapeElement>()) {
            _commitShape(box, fragBuilder, resolveTo);
        } else if (box.isSvgRootBox()) {
            auto resolvedRect = _resolveRectangle(*box.style, resolveTo);
            auto root = _commitRoot(
                input,
                box,
                {resolvedRect.x, resolvedRect.y},
                {resolvedRect.width, resolvedRect.height}
            );
            fragBuilder.addChildIfAny(Some(root));
        } else if (box.isSvgForeignObjectBox()) {
            auto resolvedRect = _resolveRectangle(*box.style, resolveTo);

            Input childInput{
                .fragmentainer = input.fragmentainer,
                .generateFragment = true,
                .usedSpacings = {},
                .knownSize = {
                    Some(resolvedRect.width),
                    Some(resolvedRect.height),
                },
                .position = {resolvedRect.x, resolvedRect.y},
            };

            auto output = layoutBorderBox(box, childInput);
            fragBuilder.addChildIfAny(output.fragment);

        } else if (box.isSvg()) {
            auto nestedGroupFragBuilder = FragmentBuilder{box};

            _commitChildren(input, box, nestedGroupFragBuilder, resolveTo);

            fragBuilder.addChildIfAny(Some(nestedGroupFragBuilder.buildSvgGroup()));
        } else {
            unreachable();
        }
    }

    void _commitChildren(Input const& input, Box& group, FragmentBuilder& fragBuilder, Vec2Au resolveTo) {
        for (auto& c : group.children())
            _commitElement(input, c, fragBuilder, resolveTo);
    }

    // https://svgwg.org/svg2-draft/coords.html#ComputingAViewportsTransform
    Math::Trans2f _computeEquivalentTransformOfSVGViewport(Style::SvgViewBox const& vb, Vec2Au const& position, Vec2Au const& size) {
        // 1. Let vb-x, vb-y, vb-width, vb-height be the min-x, min-y, width and height values of the viewBox attribute
        // respectively.
        // 2. Let e-x, e-y, e-width, e-height be the position and size of the element respectively.

        // 3. Let align be the align value of preserveAspectRatio, or 'xMidYMid' if preserveAspectRatio is not defined.
        // FIXME: preserveAspectRatio still not implemented
        Opt<Style::SvgAlignAxis> align = Some(Style::SvgAlignAxis{Style::SvgAlignAxis::MID, Style::SvgAlignAxis::MID});

        // 4. Let meetOrSlice be the meetOrSlice value of preserveAspectRatio, or 'meet' if preserveAspectRatio is not
        // defined or if meetOrSlice is missing from this value.
        // FIXME: preserveAspectRatio still not implemented
        Style::SvgMeetOrSlice meetOrSlice{Style::SvgMeetOrSlice::MEET};

        // 5. Initialize scale-x to e-width/vb-width.
        f64 scaleX = (f64)size.x / vb.width;

        // 6. Initialize scale-y to e-height/vb-height.
        f64 scaleY = (f64)size.y / vb.height;

        // 7. If align is not 'none' and meetOrSlice is 'meet', set the larger of scale-x and scale-y to the smaller.
        // 8. Otherwise, if align is not 'none' and meetOrSlice is 'slice', set the smaller of scale-x and scale-y to
        // the larger.
        if (align != NONE and meetOrSlice == Style::SvgMeetOrSlice::MEET) {
            scaleY = scaleX = min(scaleX, scaleY);
        } else if (align != NONE and meetOrSlice == Style::SvgMeetOrSlice::SLICE) {
            scaleY = scaleX = max(scaleX, scaleY);
        }

        // 9. Initialize translate-x to e-x - (vb-x * scale-x).
        f64 translateX = (f64)position.x - (vb.minX * scaleX);

        // 10. Initialize translate-y to e-y - (vb-y * scale-y)
        f64 translateY = (f64)position.y - (vb.minY * scaleY);

        if (align) {
            // 11. If align contains 'xMid', add (e-width - vb-width * scale-x) / 2 to translate-x.
            if (align->x == Style::SvgAlignAxis::MID) {
                translateX += ((f64)size.x - vb.width * scaleX) / 2;
            }

            // 12. If align contains 'xMax', add (e-width - vb-width * scale-x) to translate-x.
            if (align->x == Style::SvgAlignAxis::MAX) {
                translateX += ((f64)size.x - vb.width * scaleX);
            }

            // 13. If align contains 'yMid', add (e-height - vb-height * scale-y) / 2 to translate-y.
            if (align->y == Style::SvgAlignAxis::MID) {
                translateY += ((f64)size.y - vb.height * scaleY) / 2;
            }

            // 14. If align contains 'yMax', add (e-height - vb-height * scale-y) to translate-y.
            if (align->y == Style::SvgAlignAxis::MAX) {
                translateY += ((f64)size.y - vb.height * scaleY);
            }
        }

        return Math::Trans2f::translate({(f64)translateX, (f64)translateY}).scaled({(f64)scaleX, (f64)scaleY});
    }

    Rc<Fragment> _commitRoot(Input const& input, Box& box, Vec2Au position, Vec2Au size) {
        auto viewbox = box.style->svg->viewBox;

        Math::Trans2f trans = Math::Trans2f::translate(position.cast<f64>());
        if (viewbox)
            trans = _computeEquivalentTransformOfSVGViewport(*viewbox, position, size);

        auto rootFragBuilder = FragmentBuilder{box};

        auto boundingBox = RectAu{position, size};

        _commitChildren(input, box, rootFragBuilder, _resolvePercentageRelative(viewbox, trans, boundingBox));

        return rootFragBuilder.buildSvgRoot(trans, boundingBox);
    }

    // https://www.w3.org/TR/css-images-3/#default-sizing
    // NOTE: not fully compliant
    Vec2Au _defaultSizing(Math::Vec2<Opt<Au>> knownSize, Opt<f64> aspectRatio, Vec2Au defaultSize) {
        // If the specified size is a definite width and height, the concrete object size is given that width and height.
        if (knownSize.x and knownSize.y)
            return {*knownSize.x, *knownSize.y};

        Vec2Au size = defaultSize;
        if (knownSize.x) {
            size.x = *knownSize.x;
            if (aspectRatio)
                size.y = size.x / *aspectRatio;
        } else if (knownSize.y) {
            size.y = *knownSize.y;
            if (aspectRatio)
                size.x = size.y * *aspectRatio;
        } else if (aspectRatio) {
            size.y = size.x / *aspectRatio;
        }

        return size;
    }

    Output run(Box& box, Input input, [[maybe_unused]] usize startAt, [[maybe_unused]] Opt<usize> stopAt) override {
        // NOTE: Must be checked before entering the monolithic box, breaks are never allowed inside of it.
        bool isDiscoveryMode = input.fragmentainer->isDiscoveryMode();

        input.fragmentainer->enterMonolithicBox();
        Defer _ = [&] {
            input.fragmentainer->leaveMonolithicBox();
        };

        auto aspectRatio = intrinsicAspectRatio(
            box.style->svg->viewBox,
            box.style->sizing->width,
            box.style->sizing->height
        );
        auto size = _defaultSizing(input.knownSize, aspectRatio, input.containingBlock);

        auto fragment = _commitRoot(input, box, input.position, size);

        if (isDiscoveryMode and
            not input.fragmentainer->acceptsFit(
                input.position.y,
                size.y,
                input.pendingVerticalSizes,
                input.atFragmentainerStart
            )) {
            return {
                .fragment = Some(fragment),
                .size = {},
                .completelyLaidOut = false,
                .breakpoint = Some(Breakpoint::overflow()),
                .firstBaselineSet = BaselinePositionsSet::fromSinglePosition(size.y),
                .lastBaselineSet = BaselinePositionsSet::fromSinglePosition(size.y),
            };
        }

        return {
            .fragment = Some(fragment),
            .size = size,
            .completelyLaidOut = true,
            .breakpoint = Some(Breakpoint::bottomOfMonolithicBox(box)),
            .firstBaselineSet = BaselinePositionsSet::fromSinglePosition(size.y),
            .lastBaselineSet = BaselinePositionsSet::fromSinglePosition(size.y),
        };
    }
};

export Rc<FormatingContext> constructSvgFormatingContext(Box&) {
    return makeRc<SvgFormatingContext>();
}

} // namespace Vaev::Layout

#include "Contours.h"
#include "Shadow.h"
#include "Surface.h"

#include <algorithm>
#include <cmath>
#include <qotik/gui/Box.h>

namespace qotik
{
RectF Box::visualBounds(RectF rect) const
{
    if (rect.isEmpty() || !(opacity > 0) || (!background.alpha() && !border.isEnabled() && !effects))
    {
        return {};
    }

    auto       bounds = shape.type() == Shape::Type::Path ? shape.outline(rect).bounds() : rect;
    const auto base   = bounds;

    if (effects && effects->outline.pen.isEnabled() && !bounds.isEmpty())
    {
        const float gap = (std::max)(0.f, effects->outline.offset + effects->outline.pen.width());
        bounds          = bounds.adjusted(-gap, -gap, gap, gap);
    }

    if (effects && !base.isEmpty())
    {
        for (const auto& shadow : effects->shadows)
        {
            if (shadow.inset || !shadow.color.alpha())
            {
                continue;
            }

            const float pad  = (std::max)(0.f, shadow.spread) + (std::max)(0.f, shadow.blur);
            auto        area = base.adjusted(-pad, -pad, pad, pad);
            area.translate(shadow.offset.x(), shadow.offset.y());
            bounds = bounds.united(area);
        }
    }

    return bounds;
}

namespace
{
    void drawEdges(detail::Surface& surface, const PainterPath& path, const Borders& sides)
    {
        auto*      geometry = detail::PathGeometry::get(path);
        const auto r        = path.bounds();
        if (r.isEmpty())
        {
            return;
        }

        // Use one antialiased ring for all sides. Color partitions inside it share
        // aliased boundaries, so adjacent translucent pens never expose a hairline.
        const auto                    width = [](Pen pen) { return (std::max)(0.f, pen.width()); };
        const float                   left = width(sides.left), right = width(sides.right), top = width(sides.top),
                                      bottom = width(sides.bottom);
        const float                   sx     = left + right > r.width() ? r.width() / (left + right) : 1;
        const float                   sy     = top + bottom > r.height() ? r.height() / (top + bottom) : 1;
        const auto                    inner  = r.adjusted(left * sx, top * sy, -right * sx, -bottom * sy);
        detail::ComPtr<ID2D1Geometry> ring(geometry);
        if (!inner.isEmpty())
        {
            const float a = inner.width() / r.width(), b = inner.height() / r.height();
            const auto  map = D2D1::Matrix3x2F(a, 0, 0, b, inner.x() - a * r.x(), inner.y() - b * r.y());
            detail::ComPtr<ID2D1TransformedGeometry> inset;
            detail::checkResult(detail::factory()->CreateTransformedGeometry(geometry, map, inset.GetAddressOf()),
                                "Inset sides");
            ring = detail::combine(geometry, inset.Get(), D2D1_COMBINE_MODE_EXCLUDE);
        }

        const PointF a = r.topLeft(), b(r.right(), r.top()), c(r.right(), r.bottom()), d(r.left(), r.bottom());
        const PointF i = inner.topLeft(), j(inner.right(), inner.top()), k(inner.right(), inner.bottom()),
                     l(inner.left(), inner.bottom());
        detail::ComPtr<ID2D1Layer> layer;
        detail::checkResult(surface.target->CreateLayer(nullptr, layer.GetAddressOf()), "Side mask");
        const auto side = [&](Pen pen, PointF start, PointF end, PointF innerEnd, PointF innerStart) {
            if (!pen.isEnabled())
            {
                return;
            }

            PainterPath area;
            area.moveTo(start);
            area.lineTo(end);
            area.lineTo(innerEnd);
            area.lineTo(inner.center());
            area.lineTo(innerStart);
            area.closeSubpath();
            auto params = D2D1::LayerParameters(D2D1::InfiniteRect(),
                                                detail::PathGeometry::get(area),
                                                D2D1_ANTIALIAS_MODE_ALIASED);
            surface.target->PushLayer(params, layer.Get());
            surface.target->FillGeometry(ring.Get(), surface.ink(pen.color()));
            surface.target->PopLayer();
        };

        side(sides.top, a, b, j, i);
        side(sides.right, b, c, k, j);
        side(sides.bottom, c, d, l, k);
        side(sides.left, d, a, i, l);
    }

    void drawOutline(detail::Surface& surface, const PainterPath& path, const Outline& outline)
    {
        auto*      geometry = detail::PathGeometry::get(path);
        const auto outer    = detail::offset(geometry, outline.offset + outline.pen.width());
        const auto inner    = detail::offset(geometry, outline.offset);
        const auto ring     = detail::combine(outer.Get(), inner.Get(), D2D1_COMBINE_MODE_EXCLUDE);
        surface.target->FillGeometry(ring.Get(), surface.ink(outline.pen.color()));
    }

    void drawBevel(detail::Surface& surface, const PainterPath& path, const Bevel& bevel)
    {
        auto*       geometry = detail::PathGeometry::get(path);
        const bool  twice    = bevel.type == Bevel::Ridge || bevel.type == Bevel::Groove;
        const float width    = twice ? bevel.width / 2 : bevel.width;
        const auto  slope    = [&](ID2D1Geometry* contour, bool sunken) {
            const auto band  = detail::innerStroke(contour, width);
            const auto shade = [&](float shift, Color color) {
                detail::ComPtr<ID2D1TransformedGeometry> copy;
                const auto                               map = D2D1::Matrix3x2F::Translation(shift, shift);
                detail::checkResult(detail::factory()->CreateTransformedGeometry(contour, map, copy.GetAddressOf()),
                                    "Relief offset");
                const auto face = detail::combine(band.Get(), copy.Get(), D2D1_COMBINE_MODE_EXCLUDE);
                surface.target->FillGeometry(face.Get(), surface.ink(color));
            };

            shade(width, sunken ? bevel.dark : bevel.light);
            shade(-width, sunken ? bevel.light : bevel.dark);
        };

        const bool sunken = bevel.type == Bevel::Sunken || bevel.type == Bevel::Groove;
        slope(geometry, sunken);
        if (twice)
        {
            const auto inner = detail::offset(geometry, -width);
            slope(inner.Get(), !sunken);
        }
    }

    class OpacityGroup
    {
    public:
        OpacityGroup(ID2D1RenderTarget* target, float opacity)
            : target(target)
        {
            if (opacity < 1)
            {
                detail::checkResult(target->CreateLayer(nullptr, layer.GetAddressOf()), "CreateLayer");
                auto params    = D2D1::LayerParameters();
                params.opacity = opacity;
                target->PushLayer(params, layer.Get());
            }
        }

        ~OpacityGroup()
        {
            if (layer)
            {
                target->PopLayer();
            }
        }

    private:
        ID2D1RenderTarget*         target;
        detail::ComPtr<ID2D1Layer> layer;
    };
} // namespace

void Painter::drawBox(RectF r, const Box& box)
{
    d->recordWrite();
    const bool border = box.border.isEnabled(), fill = box.background.alpha() != 0;
    if (r.isEmpty() || !(box.opacity > 0) || (!fill && !border && !box.effects))
    {
        return;
    }

    const float opacity = (std::min)(box.opacity, 1.f);
    if (box.effects)
    {
        const auto path = box.shape.outline(r);
        if (path.isEmpty())
        {
            return;
        }

        const auto backdrop = box.effects->backdropBlur > 0 ? d->background(path.bounds(), box.effects->backdropBlur) :
                                                              detail::ComPtr<ID2D1BitmapBrush>();
        OpacityGroup group(d->target, opacity);
        for (const auto& shadow : box.effects->shadows)
        {
            if (!shadow.inset)
            {
                detail::drawShadow(*d, path, shadow);
            }
        }

        if (backdrop)
        {
            d->target->FillGeometry(detail::PathGeometry::get(path), backdrop.Get());
        }

        if (fill)
        {
            fillPath(path, box.background);
        }

        for (const auto& layer : box.effects->backgrounds)
        {
            if (layer.image)
            {
                fillPath(path, *layer.image);
            }
            else if (layer.gradient)
            {
                fillPath(path, *layer.gradient);
            }
            else
            {
                fillPath(path, layer.color);
            }
        }

        for (const auto& shadow : box.effects->shadows)
        {
            if (shadow.inset)
            {
                detail::drawShadow(*d, path, shadow);
            }
        }

        if (box.effects->bevel.width > 0)
        {
            drawBevel(*d, path, box.effects->bevel);
        }

        if (box.effects->borders)
        {
            drawEdges(*d, path, *box.effects->borders);
        }
        else if (border)
        {
            strokePathInside(path, box.border);
        }

        if (box.effects->outline.pen.isEnabled())
        {
            drawOutline(*d, path, box.effects->outline);
        }

        return;
    }

    // Only overlapping paints require an isolated opacity group.
    OpacityGroup group(d->target, fill && border ? opacity : 1);
    const auto   ink = [&](Color color) {
        if (opacity == 1 || (fill && border))
        {
            return color;
        }

        return Color(color.red(),
                     color.green(),
                     color.blue(),
                     static_cast<std::uint8_t>(std::round(color.alpha() * opacity)));
    };

    const auto  type         = box.shape.type();
    const auto  corners      = box.shape.radii(r);
    const float radius       = corners.topLeft;
    const bool  uniform      = type == Shape::Type::Capsule
                            || (type == Shape::Type::Rectangle && radius == corners.topRight && radius == corners.bottomRight
                                && radius == corners.bottomLeft);
    const float width        = box.border.width();
    const float half         = width / 2;
    const bool  ellipse      = type == Shape::Type::Ellipse;
    const bool  simpleStroke = !border
                            || (uniform && (radius == 0 || width <= radius)
                                && width < (std::min)(r.width(), r.height()));
    if ((uniform || ellipse) && simpleStroke)
    {
        if (fill)
        {
            auto* brush = d->ink(ink(box.background));
            if (ellipse)
            {
                d->target->FillEllipse(D2D1::Ellipse(detail::point(r.center()), r.width() / 2, r.height() / 2), brush);
            }
            else if (radius > 0)
            {
                d->target->FillRoundedRectangle(D2D1::RoundedRect(detail::bounds(r), radius, radius), brush);
            }
            else
            {
                d->target->FillRectangle(detail::bounds(r), brush);
            }
        }

        if (border)
        {
            auto*      brush = d->ink(ink(box.border.color()));
            const auto inset = detail::bounds(r.adjusted(half, half, -half, -half));
            if (radius > 0)
            {
                d->target->DrawRoundedRectangle(D2D1::RoundedRect(inset, radius - half, radius - half), brush, width);
            }
            else
            {
                d->target->DrawRectangle(inset, brush, width);
            }
        }

        return;
    }

    const auto path = box.shape.outline(r);
    if (fill)
    {
        fillPath(path, ink(box.background));
    }

    if (border)
    {
        strokePathInside(path, Pen(ink(box.border.color()), width));
    }
}
} // namespace qotik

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

    return shape.type() == Shape::Type::Path ? shape.outline(rect).bounds() : rect;
}

namespace
{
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

        OpacityGroup group(d->target, opacity);
        if (fill)
        {
            fillPath(path, box.background);
        }

        for (const auto& layer : box.effects->backgrounds)
        {
            if (layer.gradient)
            {
                fillPath(path, *layer.gradient);
            }
            else
            {
                fillPath(path, layer.color);
            }
        }

        if (border)
        {
            strokePathInside(path, box.border);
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

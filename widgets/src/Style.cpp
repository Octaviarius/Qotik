#include <algorithm>
#include <qotik/widgets/Style.h>

namespace qotik
{
PainterPath Style::outline(Primitive element, Rect bounds) const
{
    PainterPath path;
    if (bounds.isEmpty())
    {
        return path;
    }

    const RectF r(bounds);
    const float limit  = (std::min)(r.width(), r.height()) * 0.5f;
    const bool  round  = element == Primitive::Handle || element == Primitive::Track || element == Primitive::Progress;
    const float radius = round ? limit : (std::min)(limit, metrics.radius);
    if (radius <= 0)
    {
        path.moveTo(r.topLeft());
        path.lineTo(r.right(), r.top());
        path.lineTo(r.right(), r.bottom());
        path.lineTo(r.left(), r.bottom());
    }
    else
    {
        const float d = 2 * radius;
        path.moveTo(r.left() + radius, r.top());
        path.arcTo({r.right() - d, r.top(), d, d}, 90, -90);
        path.arcTo({r.right() - d, r.bottom() - d, d, d}, 0, -90);
        path.arcTo({r.left(), r.bottom() - d, d, d}, -90, -90);
        path.arcTo({r.left(), r.top(), d, d}, 180, -90);
    }

    path.closeSubpath();
    return path;
}

bool Style::contains(Primitive element, Rect bounds, Point point) const
{
    return bounds.contains(point) && outline(element, bounds).contains(PointF(point) + PointF(0.5f, 0.5f));
}
} // namespace qotik

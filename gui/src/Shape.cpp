#include "Outlines.h"

#include <algorithm>
#include <cmath>
#include <qotik/gui/Shape.h>
#include <vector>

namespace qotik
{
namespace
{
    struct Outline
    {
        Shape::Type  type;
        RectF        bounds;
        CornerRadius corners;
        PainterPath  path;
    };

    thread_local std::vector<Outline> outlines;
    thread_local std::size_t          nextOutline = 0;
} // namespace

void detail::releaseOutlines() noexcept
{
    outlines.clear();
    nextOutline = 0;
}

CornerRadius Shape::radii(RectF r) const noexcept
{
    if (r.isEmpty())
    {
        return {};
    }

    if (m_type == Type::Capsule)
    {
        const float a = (std::min)(r.width(), r.height()) / 2;
        return {a, a, a, a};
    }

    if (m_type != Type::Rectangle)
    {
        return {};
    }

    const float a = (std::max)(0.f, m_radius.topLeft);
    const float b = (std::max)(0.f, m_radius.topRight);
    const float c = (std::max)(0.f, m_radius.bottomRight);
    const float d = (std::max)(0.f, m_radius.bottomLeft);
    const float
        scale = 1
              / (std::max)({1.f, (a + b) / r.width(), (c + d) / r.width(), (a + d) / r.height(), (b + c) / r.height()});
    return {a * scale, b * scale, c * scale, d * scale};
}

PainterPath Shape::outline(RectF r) const
{
    if (r.isEmpty())
    {
        return {};
    }

    if (m_type == Type::Path)
    {
        return *m_path;
    }

    const auto c        = radii(r);
    const bool reusable = m_type != Type::Slanted && isGuiThread();
    if (reusable)
    {
        for (const auto& entry : outlines)
        {
            const auto& a = entry.corners;
            if (entry.type == m_type && entry.bounds == r && a.topLeft == c.topLeft && a.topRight == c.topRight
                && a.bottomLeft == c.bottomLeft && a.bottomRight == c.bottomRight)
            {
                return entry.path;
            }
        }
    }

    PainterPath path;

    const float l = r.left(), t = r.top(), b = r.bottom(), x = r.right();
    if (m_type == Type::Ellipse)
    {
        path.arcTo(r, 0, -360);
    }
    else if (m_type == Type::Slanted)
    {
        const float dx    = m_slant.offset;
        const float width = r.width() - std::abs(dx);
        if (width <= 0)
        {
            return path;
        }

        // Insetting both parallel edge pairs by radius moves the two corner
        // centers on each horizontal edge towards each other by 2*r*length/height.
        const float length = std::hypot(dx, r.height());
        const float radius = (std::max)(0.f,
                                        (std::min)({m_slant.radius,
                                                    r.height() / 2,
                                                    width * r.height() / (2 * length)}));
        const float a = l + (std::max)(0.f, dx), d = a - dx;
        if (radius == 0)
        {
            path.moveTo(a, t);
            path.lineTo(a + width, t);
            path.lineTo(d + width, b);
            path.lineTo(d, b);
        }
        else
        {
            const float left = radius * (length - dx) / r.height(), right = radius * (length + dx) / r.height();
            const float angle = std::atan2(dx, r.height()) * 180.f / 3.14159265358979323846f;
            const auto  arc   = [&](float cx, float cy, float start, float sweep) {
                path.arcTo({cx - radius, cy - radius, 2 * radius, 2 * radius}, start, sweep);
            };

            arc(a + left, t + radius, 180 - angle, angle - 90);
            arc(a + width - right, t + radius, 90, -90 - angle);
            arc(d + width - left, b - radius, -angle, angle - 90);
            arc(d + right, b - radius, -90, -90 - angle);
        }
    }
    else
    {
        const auto corner = [&](float cx, float cy, float radius, float start) {
            if (radius > 0)
            {
                path.arcTo({cx - radius, cy - radius, 2 * radius, 2 * radius}, start, -90);
            }
            else
            {
                path.lineTo(cx, cy);
            }
        };

        path.moveTo(l + c.topLeft, t);
        corner(x - c.topRight, t + c.topRight, c.topRight, 90);
        corner(x - c.bottomRight, b - c.bottomRight, c.bottomRight, 0);
        corner(l + c.bottomLeft, b - c.bottomLeft, c.bottomLeft, -90);
        corner(l + c.topLeft, t + c.topLeft, c.topLeft, 180);
    }

    path.closeSubpath();
    if (reusable)
    {
        // PainterPath detaches on modification. Never retain a caller's borrowed path.
        if (outlines.size() < 64)
        {
            outlines.push_back({m_type, r, c, path});
        }
        else
        {
            outlines[nextOutline] = {m_type, r, c, path};
            nextOutline           = (nextOutline + 1) % outlines.size();
        }
    }

    return path;
}

bool Shape::contains(RectF r, PointF p) const
{
    if (r.isEmpty())
    {
        return false;
    }

    if (m_type == Type::Path)
    {
        return m_path->contains(p);
    }

    if (!r.contains(p))
    {
        return false;
    }

    if (m_type == Type::Slanted)
    {
        return outline(r).contains(p);
    }

    const auto inside = [&](float cx, float cy, float rx, float ry) {
        const float dx = (p.x() - cx) / rx, dy = (p.y() - cy) / ry;
        return dx * dx + dy * dy <= 1;
    };

    if (m_type == Type::Ellipse)
    {
        return inside(r.center().x(), r.center().y(), r.width() / 2, r.height() / 2);
    }

    const auto c      = radii(r);
    const auto corner = [&](float x, float y, float a, float sx, float sy) {
        return (p.x() - x) * sx >= a || (p.y() - y) * sy >= a || inside(x + sx * a, y + sy * a, a, a);
    };

    return corner(r.left(), r.top(), c.topLeft, 1, 1) && corner(r.right(), r.top(), c.topRight, -1, 1)
        && corner(r.right(), r.bottom(), c.bottomRight, -1, -1) && corner(r.left(), r.bottom(), c.bottomLeft, 1, -1);
}
} // namespace qotik

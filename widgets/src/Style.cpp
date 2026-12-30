#include "StyleDrawing.h"

#include <algorithm>
#include <cmath>
#include <qotik/gui/FontMetrics.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/Style.h>

namespace qotik
{
Style::Style()                        = default;
Style::Style(const Style&)            = default;
Style& Style::operator=(const Style&) = default;
Style::~Style()                       = default;

PainterPath Style::outline(Primitive element, Rect bounds) const
{
    const bool round = element == Primitive::Handle || element == Primitive::Track || element == Primitive::Progress;
    return detail::roundedOutline(bounds, round ? (std::min)(bounds.width(), bounds.height()) * 0.5f : metrics.radius);
}

PainterPath detail::roundedOutline(Rect bounds, float radius)
{
    PainterPath path;
    if (bounds.isEmpty())
    {
        return path;
    }

    const RectF r(bounds);
    radius = (std::min)(radius, (std::min)(r.width(), r.height()) * 0.5f);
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

void Style::drawPanel(Painter& p, Rect r, States) const
{
    if (r.isEmpty())
    {
        return;
    }

    p.fillPath(outline(Primitive::Panel, r), palette.panel);
}

void Style::drawButton(Painter& p, Rect r, States states) const
{
    if (r.isEmpty())
    {
        return;
    }

    p.fillPath(outline(Primitive::Button, r), palette.accent.color(states));
}

void Style::drawTrack(Painter& p, Rect r, States) const
{
    if (r.isEmpty())
    {
        return;
    }

    p.fillPath(outline(Primitive::Track, r), palette.track);
}

void Style::drawHandle(Painter& p, Rect r, States states) const
{
    if (r.isEmpty())
    {
        return;
    }

    p.fillPath(outline(Primitive::Handle, r), palette.accent.color(states));
}

void Style::drawProgress(Painter& p, Rect r, States states) const
{
    if (r.isEmpty())
    {
        return;
    }

    p.fillPath(outline(Primitive::Progress, r), palette.accent.color(states));
}

void Style::drawField(Painter& p, Rect r, States states) const
{
    if (r.isEmpty())
    {
        return;
    }

    const auto path = outline(Primitive::Field, r);
    p.fillPath(path, palette.field);
    const auto edge = states.testFlag(State::Focused) ? palette.focus : palette.border;
    p.strokePathInside(path, Pen(edge, metrics.borderWidth));
}

void Style::drawText(Painter& p, Rect r, States states, const std::string& text, Alignment alignment, TextRole role)
    const
{
    if (r.isEmpty())
    {
        return;
    }

    const Color fg = role == TextRole::OnAccent      ? palette.onAccent :
                     states.testFlag(State::Enabled) ? palette.text :
                                                       palette.muted;
    p.save();
    p.setFont(font);
    p.setPen(fg);
    p.drawText(r, alignment, text);
    p.restore();
}

void Style::drawFocus(Painter& p, Rect r, States states, Primitive element) const
{
    if (r.isEmpty())
    {
        return;
    }

    if (states.testFlag(State::Focused))
    {
        p.strokePathInside(outline(element, r), Pen(palette.focus, metrics.focusWidth));
    }
}

void Style::drawSeparator(Painter& p, Rect r, States) const
{
    if (r.isEmpty())
    {
        return;
    }

    p.save();
    p.setPen(Pen(palette.border, metrics.borderWidth));
    const RectF bounds(r);
    const auto  center = bounds.center();
    if (r.width() >= r.height())
    {
        p.drawLine({bounds.left(), center.y()}, {bounds.right(), center.y()});
    }
    else
    {
        p.drawLine({center.x(), bounds.top()}, {center.x(), bounds.bottom()});
    }

    p.restore();
}

void Style::drawIndicator(Painter& p, Rect r, States states, IndicatorType type) const
{
    if (r.isEmpty())
    {
        return;
    }

    const bool  checked = states.testFlag(State::Checked);
    const Color accent  = palette.accent.color(states);
    const Color edge    = states.testFlag(State::Hovered) || checked ? accent : palette.border;
    const auto  path    = outline(type == IndicatorType::Radio ? Primitive::Handle : Primitive::Indicator, r);
    p.fillPath(path, checked ? accent : palette.field);
    p.strokePathInside(path, Pen(edge, metrics.borderWidth));
    if (!checked)
    {
        return;
    }

    if (type == IndicatorType::Radio)
    {
        const RectF area(r);
        const auto  center = area.center();
        const float u      = (std::min)(area.width(), area.height()) / 4;
        p.save();
        p.setBrush(palette.onAccent);
        p.setPen(Color::Transparent);
        p.drawEllipse({center.x() - u, center.y() - u, 2 * u, 2 * u});
        p.restore();
    }
    else
    {
        detail::drawCheck(p, r, palette.onAccent);
    }
}

void detail::drawCheck(Painter& p, Rect bounds, Color ink)
{
    const RectF area(bounds);
    const auto  center = area.center();
    const float u      = (std::min)(area.width(), area.height()) / 4;
    PainterPath mark;
    mark.moveTo(center + PointF(-u, 0));
    mark.lineTo(center + PointF(-0.25f * u, 0.75f * u));
    mark.lineTo(center + PointF(u, -0.75f * u));
    p.strokePath(mark, Pen(ink, (std::max)(1.f, u * 0.48f)));
}

void Style::drawArrow(Painter& p, Rect r, States states, Direction direction) const
{
    if (r.isEmpty())
    {
        return;
    }

    PointF axis;
    switch (direction)
    {
        case Direction::Left:
            axis = {-1, 0};
            break;
        case Direction::Right:
            axis = {1, 0};
            break;
        case Direction::Up:
            axis = {0, -1};
            break;
        case Direction::Down:
            axis = {0, 1};
            break;
    }

    const float  u      = (std::min)(r.width(), r.height()) * 0.25f;
    const auto   center = RectF(r).center();
    const auto   tail   = center - axis * (u * 0.5f);
    const PointF side(-axis.y() * u, axis.x() * u);
    PainterPath  path;
    path.moveTo(tail + side);
    path.lineTo(center + axis * (u * 0.5f));
    path.lineTo(tail - side);
    p.strokePath(path, Pen(states.testFlag(State::Enabled) ? palette.text : palette.muted, 2));
}

Size Style::textSize(const std::string& text) const
{
    const FontMetrics fm(font);
    return {static_cast<int>(std::ceil(fm.horizontalAdvance(text))), static_cast<int>(std::ceil(fm.height()))};
}
} // namespace qotik

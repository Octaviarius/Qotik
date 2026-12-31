#include "StyleDrawing.h"

#include <algorithm>
#include <cmath>
#include <qotik/gui/FontMetrics.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Shape.h>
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
    return detail::roundedOutline(bounds,
                                  round ? (std::min)(bounds.width(), bounds.height()) * 0.5f : metric(Metric::Radius));
}

PainterPath detail::roundedOutline(Rect bounds, float radius)
{
    return Shape::rectangle(radius).outline(RectF(bounds));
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

float Style::metric(Metric id) const
{
    switch (id)
    {
        case Metric::Padding:
            return float(metrics.padding);
        case Metric::Spacing:
            return float(metrics.spacing);
        case Metric::MinimumHeight:
            return float(metrics.minimumHeight);
        case Metric::IndicatorSize:
            return float(metrics.indicatorSize);
        case Metric::Radius:
            return metrics.radius;
        case Metric::BorderWidth:
            return metrics.borderWidth;
        case Metric::FocusWidth:
            return metrics.focusWidth;
        case Metric::TrackWidth:
            return 6;
        default:
            return 0;
    }
}

Rect Style::partRect(Control control, PartId part, const StyleOption& option) const
{
    const auto r = option.rect;
    if (r.isEmpty())
    {
        return {};
    }

    if (part == StylePart::Body)
    {
        return r;
    }

    const int side      = (std::min)(r.width(), r.height());
    const int pad       = int(metric(Metric::Padding));
    const int indicator = (std::min)(side, int(metric(Metric::IndicatorSize)));

    switch (control)
    {
        case Control::CheckBox:
        case Control::RadioButton:
            if (part == StylePart::Indicator)
            {
                return {r.x(), r.y() + (r.height() - indicator) / 2, indicator, indicator};
            }

            if (part == StylePart::Contents)
            {
                return r.adjusted(indicator + int(metric(Metric::Spacing)), 0, 0, 0);
            }

            break;
        case Control::Button:
        case Control::Item:
            if (part == StylePart::Contents)
            {
                return r.adjusted(pad, 0, -pad, 0);
            }

            break;
        case Control::LineEdit:
            if (part == StylePart::Contents)
            {
                return r.adjusted(pad, 1, -pad, -1);
            }

            break;
        case Control::ComboBox:
            if (part == StylePart::Contents)
            {
                return r.adjusted(pad, 0, -side, 0);
            }

            if (part == StylePart::Arrow)
            {
                return {r.right() - side, r.y(), side, r.height()};
            }

            break;
        case Control::Slider:
        case Control::ScrollBar:
        case Control::ProgressBar:
        {
            const auto* range = styleOptionCast<SliderOption>(option);
            if (!range)
            {
                return {};
            }

            const bool   horizontal = range->orientation == Orientation::Horizontal;
            const int    length     = horizontal ? r.width() : r.height();
            const double span       = double(range->maximum) - range->minimum;
            const double fraction = span <= 0 ?
                                        0 :
                                        (std::max)(0., (std::min)(1., (range->value - double(range->minimum)) / span));
            if (control == Control::ProgressBar)
            {
                if (part == StylePart::Track)
                {
                    return r;
                }

                if (part != StylePart::Contents)
                {
                    return {};
                }

                const int filled = int(std::round(length * fraction));
                return horizontal ? Rect(r.x(), r.y(), filled, r.height()) : Rect(r.x(), r.y(), r.width(), filled);
            }

            int thickness = (std::min)(side, int(metric(Metric::TrackWidth)));
            int extent    = length;
            int offset    = 0;
            if (part == StylePart::Handle)
            {
                extent = indicator;
                if (control == Control::ScrollBar)
                {
                    const int page = (std::max)(range->page, 0);
                    extent = span <= 0 ? length :
                                         (std::max)(indicator, int(std::round(length * double(page) / (span + page))));
                }

                thickness = (std::min)(side, extent);
                offset    = int(std::round((length - extent) * fraction));
            }
            else if (part != StylePart::Track)
            {
                return {};
            }

            return horizontal ? Rect(r.x() + offset, r.y() + (r.height() - thickness) / 2, extent, thickness) :
                                Rect(r.x() + (r.width() - thickness) / 2, r.y() + offset, thickness, extent);
        }

        default:
            break;
    }

    return {};
}

PartId Style::hitTest(Control control, Point point, const StyleOption& option) const
{
    if (!option.rect.contains(point))
    {
        return StylePart::None;
    }

    if (control == Control::Button && !contains(Primitive::Button, option.rect, point))
    {
        return StylePart::None;
    }

    if (control == Control::Slider || control == Control::ScrollBar)
    {
        if (contains(Primitive::Handle, partRect(control, StylePart::Handle, option), point))
        {
            return StylePart::Handle;
        }

        return contains(Primitive::Track, partRect(control, StylePart::Track, option), point) ? StylePart::Track :
                                                                                                StylePart::None;
    }

    if (control == Control::ComboBox && partRect(control, StylePart::Arrow, option).contains(point))
    {
        return StylePart::Arrow;
    }

    if ((control == Control::CheckBox || control == Control::RadioButton)
        && partRect(control, StylePart::Indicator, option).contains(point))
    {
        return StylePart::Indicator;
    }

    return StylePart::Body;
}

Size Style::sizeFromContents(Control control, Size size, const StyleOption& option) const
{
    const int pad = int(metric(Metric::Padding)), side = int(metric(Metric::IndicatorSize));
    switch (control)
    {
        case Control::Button:
            return {size.width() + 4 * pad, (std::max)(int(metric(Metric::MinimumHeight)), size.height() + 2 * pad)};
        case Control::CheckBox:
        case Control::RadioButton:
            return {side + (size.width() ? int(metric(Metric::Spacing)) : 0) + size.width(),
                    (std::max)(side, size.height())};
        case Control::Slider:
        case Control::ScrollBar:
        {
            const auto* slider = styleOptionCast<SliderOption>(option);
            return slider && slider->orientation == Orientation::Vertical ? Size(side, 120) : Size(120, side);
        }

        case Control::ComboBox:
        case Control::LineEdit:
        {
            const int h = (std::max)(int(metric(Metric::MinimumHeight)), size.height() + 2 * pad);
            return {size.width() + 2 * pad + (control == Control::ComboBox ? h : 0), h};
        }

        default:
            return size;
    }
}
} // namespace qotik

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

Shape Style::shape(Primitive element, Rect) const
{
    const bool round = element == Primitive::Handle || element == Primitive::Track || element == Primitive::Progress;
    return round ? Shape::capsule() : Shape::rectangle(metric(Metric::Radius));
}

PainterPath Style::outline(Primitive element, Rect bounds) const
{
    return shape(element, bounds).outline(RectF(bounds));
}

bool Style::contains(Primitive element, Rect bounds, Point point) const
{
    return bounds.contains(point) && shape(element, bounds).contains(RectF(bounds), PointF(point) + PointF(0.5f, 0.5f));
}

void detail::drawCheck(Painter& p, Rect bounds, Color ink, States states)
{
    const RectF area(bounds);
    const auto  center = area.center();
    const float u      = (std::min)(area.width(), area.height()) / 4;
    if (states.testFlag(State::PartiallyChecked))
    {
        const float height = (std::max)(1.f, u * 0.6f);
        p.fillRect({center.x() - u, center.y() - height / 2, 2 * u, height}, ink);
        return;
    }

    PainterPath mark;
    mark.moveTo(center + PointF(-u, 0));
    mark.lineTo(center + PointF(-0.25f * u, 0.75f * u));
    mark.lineTo(center + PointF(u, -0.75f * u));
    p.strokePath(mark, Pen(ink, (std::max)(1.f, u * 0.48f)));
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
        case Control::ToolButton:
        case Control::MenuItem:
        case Control::Item:
            if (control == Control::Button && option.states.testFlag(State::HasMenu))
            {
                const int width = (std::min)(indicator, (std::max)(0, r.width() - 2 * pad));
                if (part == StylePart::Arrow)
                {
                    return {r.right() - pad - width, r.y() + (r.height() - width) / 2, width, width};
                }

                if (part == StylePart::Contents)
                {
                    return r.adjusted(pad, 0, -pad - width - int(metric(Metric::Spacing)), 0).intersected(r);
                }
            }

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
        case Control::Switch:
        {
            // Keep both end positions visible when the switch is narrower than its hint.
            const int height = (std::min)(indicator, (std::max)(1, r.width() / 2));
            const int width  = (std::min)(r.width(), 2 * height);
            const int top    = r.y() + (r.height() - height) / 2;
            if (part == StylePart::Track)
            {
                return {r.x(), top, width, height};
            }

            if (part == StylePart::Handle && height > 0)
            {
                const int inset    = (std::min)(2, (height - 1) / 2);
                const int x        = option.states.testFlag(State::Checked) ? width - height : 0;
                const int diameter = height - 2 * inset;
                return {r.x() + x + inset, top + inset, diameter, diameter};
            }

            if (part == StylePart::Contents)
            {
                return r.adjusted(width + int(metric(Metric::Spacing)), 0, 0, 0);
            }

            break;
        }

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
            const double fraction   = detail::rangeFraction(*range);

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

            const bool scroll = control == Control::ScrollBar;
            // Keep at least half the axis available for the thumb on short bars.
            const int button  = scroll ? (std::min)(side, length / 4) : 0;
            if (scroll && (part == StylePart::Decrement || part == StylePart::Increment))
            {
                const int start = part == StylePart::Decrement ? 0 : length - button;
                return horizontal ? Rect(r.x() + start, r.y(), button, r.height()) :
                                    Rect(r.x(), r.y() + start, r.width(), button);
            }

            const int channel   = length - 2 * button;
            int       thickness = scroll ? side : (std::min)(side, int(metric(Metric::TrackWidth)));
            int       extent    = channel;
            int       offset    = button;
            if (part == StylePart::Handle)
            {
                extent = indicator;
                if (control == Control::ScrollBar)
                {
                    extent = channel;
                    if (span > 0 && channel > 1)
                    {
                        // Reserve one pixel of travel even if almost all of the content fits.
                        const int page   = (std::max)(range->page, 0);
                        const int scaled = int(std::round(channel * double(page) / (span + page)));
                        extent           = (std::min)(channel - 1, (std::max)(indicator, scaled));
                    }
                }

                thickness  = (std::min)(side, extent);
                offset    += int(std::round((channel - extent) * fraction));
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

    if (control == Control::ScrollBar)
    {
        for (auto id : {StylePart::Decrement, StylePart::Increment})
        {
            if (partRect(control, id, option).contains(point))
            {
                return id;
            }
        }
    }

    if (control == Control::Slider || control == Control::ScrollBar)
    {
        if (contains(Primitive::Handle, partRect(control, StylePart::Handle, option), point))
        {
            return StylePart::Handle;
        }

        const Rect track  = partRect(control, StylePart::Track, option);
        const bool inside = control == Control::ScrollBar ? track.contains(point) :
                                                            contains(Primitive::Track, track, point);
        return inside ? StylePart::Track : StylePart::None;
    }

    if (control == Control::Switch)
    {
        if (contains(Primitive::Handle, partRect(control, StylePart::Handle, option), point))
        {
            return StylePart::Handle;
        }

        return contains(Primitive::Track, partRect(control, StylePart::Track, option), point) ? StylePart::Track :
                                                                                                StylePart::Body;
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
        case Control::ToolButton:
            if (control == Control::Button && option.states.testFlag(State::HasMenu))
            {
                size = {size.width() + side + int(metric(Metric::Spacing)), (std::max)(size.height(), side)};
            }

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

        case Control::Switch:
            return {2 * side + (size.width() ? int(metric(Metric::Spacing)) : 0) + size.width(),
                    (std::max)(side, size.height())};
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

Size Style::labelSize(const TextOption& option) const
{
    const auto& icon = option.icon;
    if (!icon.isVisible())
    {
        return option.text ? textSize(*option.text) : Size();
    }

    if (!option.text || option.text->empty() || icon.position == IconPosition::Only)
    {
        return icon.size;
    }

    const auto caption = textSize(*option.text);
    const int  gap     = int(metric(Metric::Spacing));
    if (icon.position == IconPosition::Top || icon.position == IconPosition::Bottom)
    {
        return {(std::max)(caption.width(), icon.size.width()), caption.height() + gap + icon.size.height()};
    }

    return {caption.width() + gap + icon.size.width(), (std::max)(caption.height(), icon.size.height())};
}
} // namespace qotik

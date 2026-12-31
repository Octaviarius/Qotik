#include "StyleDrawing.h"

#include <algorithm>
#include <cmath>
#include <qotik/gui/Box.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>
namespace qotik
{
void detail::drawDropDown(const Style& style, Painter& p, const FieldOption& field, TextRole role)
{
    TextOption label(field);
    label.role = role;
    label.text = field.text;
    label.rect = style.partRect(Control::ComboBox, StylePart::Contents, field);
    style.drawPrimitive(p, Primitive::Text, label);
    MarkOption arrow(field);
    arrow.element   = Primitive::Field;
    arrow.direction = field.open ? Direction::Up : Direction::Down;
    arrow.rect      = style.partRect(Control::ComboBox, StylePart::Arrow, field);
    style.drawPrimitive(p, Primitive::Arrow, arrow);
}

CommonStyle::CommonStyle()                              = default;
CommonStyle::CommonStyle(const CommonStyle&)            = default;
CommonStyle& CommonStyle::operator=(const CommonStyle&) = default;

CommonStyle::~CommonStyle() = default;

void CommonStyle::drawPrimitive(Painter& p, Primitive element, const StyleOption& option) const
{
    const Rect r = option.rect;
    if (r.isEmpty())
    {
        return;
    }

    const auto& palette = colors(option);
    const auto  states  = option.states;
    const auto* mark    = styleOptionCast<MarkOption>(option);
    switch (element)
    {
        case Primitive::Panel:
        case Primitive::Button:
        case Primitive::Track:
        case Primitive::Handle:
        case Primitive::Progress:
        case Primitive::Field:
        case Primitive::Frame:
        case Primitive::Focus:
        {
            if (element == Primitive::Focus && !states.testFlag(State::Focused))
            {
                return;
            }

            const auto target = element == Primitive::Frame ? Primitive::Panel :
                                element == Primitive::Focus ? (mark ? mark->element : Primitive::Panel) :
                                                              element;

            Box box;
            box.shape = shape(target, r);
            if (element == Primitive::Focus || element == Primitive::Frame)
            {
                const bool focus = element == Primitive::Focus;
                box.border       = Pen(focus ? palette.focus : palette.border,
                                       metric(focus ? Metric::FocusWidth : Metric::BorderWidth));
            }
            else
            {
                box.background = element == Primitive::Panel ? palette.panel :
                                 element == Primitive::Field ? palette.field :
                                 element == Primitive::Track ? palette.track :
                                                               palette.accent.color(states);
                if (element == Primitive::Field)
                {
                    box.border = Pen(states.testFlag(State::Focused) ? palette.focus : palette.border,
                                     metric(Metric::BorderWidth));
                }
            }

            p.drawBox(r, box);
            return;
        }

        case Primitive::Tab:
        {
            const bool active = states.testFlag(State::Selected);
            if (active || states.testFlag(State::Hovered))
            {
                drawPrimitive(p, Primitive::Panel, option);
            }

            const int height = (std::min)(r.height(), active ? 3 : 1);
            p.fillRect(Rect(r.x(), r.bottom() - height, r.width(), height),
                       active ? palette.accent.color(states) : palette.border);
            return;
        }

        case Primitive::Popup:
            p.fillRect(r, palette.field);
            return;
        case Primitive::Selection:
            p.fillRect(r, palette.selection);
            return;
        case Primitive::Text:
        {
            const auto* label = styleOptionCast<TextOption>(option);
            if (!label || (!label->text && !label->icon.isVisible()))
            {
                return;
            }

            const auto role = label->role;

            auto alignment = label->alignment;
            auto caption   = r;
            if (label->icon.isVisible())
            {
                const auto& icon = label->icon;
                const auto  pos  = icon.position;
                const auto  size = labelSize(*label);
                const int   w = (std::min)(r.width(), size.width()), h = (std::min)(r.height(), size.height());
                const int   x  = alignment == Alignment::Center ? r.x() + (r.width() - w) / 2 :
                                 alignment == Alignment::Right  ? r.right() - w :
                                                                  r.x();
                const int   y  = r.y() + (r.height() - h) / 2;
                const int   iw = (std::min)(icon.size.width(), w), ih = (std::min)(icon.size.height(), h);
                const bool  vertical = pos == IconPosition::Top || pos == IconPosition::Bottom;
                const int   ix       = vertical ? x + (w - iw) / 2 : pos == IconPosition::Right ? x + w - iw : x;
                const int   iy       = !vertical ? y + (h - ih) / 2 : pos == IconPosition::Bottom ? y + h - ih : y;
                const auto  mode     = !states.testFlag(State::Enabled) ? IconMode::Disabled :
                                       states.testFlag(State::Pressed)  ? IconMode::Pressed :
                                       states.testFlag(State::Hovered)  ? IconMode::Hovered :
                                       states.testFlag(State::Checked)  ? IconMode::Checked :
                                                                          IconMode::Normal;
                p.drawIcon(RectF(Rect(ix, iy, iw, ih)), *icon.source, mode);
                if (pos == IconPosition::Only || !label->text || label->text->empty())
                {
                    return;
                }

                const int gap = int(metric(Metric::Spacing));
                caption       = vertical ? Rect(x, pos == IconPosition::Top ? iy + ih + gap : y, w, h - ih - gap) :
                                           Rect(pos == IconPosition::Left ? ix + iw + gap : x, y, w - iw - gap, h);
                if (caption.isEmpty())
                {
                    return;
                }

                alignment = Alignment::Center;
            }

            const Color fg = states.testFlag(State::Selected) ? palette.onSelection :
                             role == TextRole::OnAccent       ? buttonInk(palette, states) :
                             states.testFlag(State::Enabled)  ? palette.text :
                                                                palette.muted;
            p.save();
            p.setFont(font);
            p.setPen(fg);
            p.drawText(caption, alignment, *label->text);
            p.restore();
            return;
        }

        case Primitive::Indicator:
        {
            const auto  type    = mark ? mark->indicator : IndicatorType::Check;
            const bool  checked = states.testFlag(State::Checked);
            const Color accent  = palette.accent.color(states);
            const Color edge    = states.testFlag(State::Hovered) || checked ? accent : palette.border;

            Box box;
            box.shape      = type == IndicatorType::Radio ? Shape::ellipse() : shape(Primitive::Indicator, r);
            box.background = checked ? accent : palette.field;
            box.border     = Pen(edge, metric(Metric::BorderWidth));
            p.drawBox(r, box);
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
                detail::drawCheck(p, r, palette.onAccent, states);
            }

            return;
        }

        case Primitive::Separator:
        {
            p.save();
            p.setPen(Pen(palette.border, metric(Metric::BorderWidth)));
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
            return;
        }

        case Primitive::Arrow:
        {
            const auto direction = mark ? mark->direction : Direction::Down;
            PointF     axis;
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
            const auto ink = states.testFlag(State::Selected)           ? palette.onSelection :
                             mark && mark->element == Primitive::Button ? buttonInk(palette, states) :
                             states.testFlag(State::Enabled)            ? palette.text :
                                                                          palette.muted;
            p.strokePath(path, Pen(ink, (std::min)(2.f, u)));
            return;
        }

        default:
            return;
    }
}

void CommonStyle::drawControl(Painter& p, Control control, const StyleOption& o) const
{
    if (o.rect.isEmpty())
    {
        return;
    }

    const auto part  = [&](PartId id) { return partRect(control, id, o); };
    const auto focus = [&](Primitive element, Rect r) {
        if (o.states.testFlag(State::Focused))
        {
            MarkOption mark(o);
            mark.element = element;
            mark.rect    = r;
            drawPrimitive(p, Primitive::Focus, mark);
        }
    };

    const auto* text = styleOptionCast<TextOption>(o);
    switch (control)
    {
        case Control::Frame:
        case Control::ScrollArea:
        case Control::TableView:
        case Control::TreeView:
        case Control::ListView:
            drawPrimitive(p, Primitive::Panel, o);
            if (o.states.testFlag(State::Bordered))
            {
                drawPrimitive(p, Primitive::Frame, o);
            }

            return;
        case Control::Label:
            drawPrimitive(p, Primitive::Text, o);
            return;
        case Control::Tab:
        {
            if (!text)
            {
                return;
            }

            auto caption      = *text;
            caption.alignment = Alignment::Center;
            const bool active = o.states.testFlag(State::Selected);
            drawPrimitive(p, Primitive::Tab, o);
            caption.states.setFlag(State::Selected, false);

            drawPrimitive(p, Primitive::Text, caption);
            if (active)
            {
                focus(Primitive::Panel, caption.rect);
            }

            return;
        }

        case Control::ToolTip:
        {
            if (!text)
            {
                return;
            }

            drawPrimitive(p, Primitive::Popup, o);
            drawPrimitive(p, Primitive::Frame, o);
            const int pad     = int(metric(Metric::Padding));
            auto      caption = *text;
            caption.rect      = o.rect.adjusted(pad, pad, -pad, -pad);
            drawControl(p, Control::Label, caption);
            return;
        }

        case Control::MenuItem:
            drawControl(p, Control::Item, o);
            return;
        case Control::ToolButton:
        {
            if (!text)
            {
                return;
            }

            auto caption      = *text;
            caption.alignment = Alignment::Center;
            caption.rect      = part(StylePart::Contents);
            if (o.states.testFlag(State::Enabled)
                && (o.states.testFlag(State::Hovered) || o.states.testFlag(State::Pressed)))
            {
                drawPrimitive(p, Primitive::Button, o);
                caption.role = TextRole::OnAccent;
            }

            drawPrimitive(p, Primitive::Text, caption);
            focus(Primitive::Button, o.rect);
            return;
        }

        case Control::Button:
        case Control::Item:
        case Control::CheckBox:
        case Control::RadioButton:
        {
            if (!text)
            {
                return;
            }

            TextOption label = *text;
            label.rect       = part(StylePart::Contents);
            if (control == Control::Button)
            {
                drawPrimitive(p, Primitive::Button, o);
                label.alignment = Alignment::Center;
                label.role      = TextRole::OnAccent;
                drawPrimitive(p, Primitive::Text, label);
                if (o.states.testFlag(State::HasMenu))
                {
                    MarkOption arrow(o);
                    arrow.element   = Primitive::Button;
                    arrow.direction = Direction::Down;
                    arrow.rect      = part(StylePart::Arrow);
                    drawPrimitive(p, Primitive::Arrow, arrow);
                }

                focus(Primitive::Button, o.rect);
            }
            else if (control == Control::Item)
            {
                const bool selected = o.states.testFlag(State::Selected);
                if (selected)
                {
                    drawPrimitive(p, Primitive::Selection, o);
                }

                label.role = selected ? TextRole::OnAccent : TextRole::Normal;
                drawPrimitive(p, Primitive::Text, label);
                if (selected)
                {
                    focus(Primitive::Panel, o.rect);
                }
            }
            else
            {
                MarkOption mark(o);
                mark.rect      = part(StylePart::Indicator);
                mark.indicator = control == Control::RadioButton ? IndicatorType::Radio : IndicatorType::Check;
                drawPrimitive(p, Primitive::Indicator, mark);
                drawPrimitive(p, Primitive::Text, label);
                focus(control == Control::RadioButton ? Primitive::Handle : Primitive::Indicator, mark.rect);
            }

            return;
        }

        case Control::ProgressBar:
        case Control::Slider:
        case Control::ScrollBar:
        {
            const auto* range = styleOptionCast<SliderOption>(o);
            if (!range)
            {
                return;
            }

            SliderOption piece = *range;
            piece.control      = control;
            if (control == Control::ScrollBar)
            {
                const bool horizontal = range->orientation == Orientation::Horizontal;
                for (auto id : {StylePart::Decrement, StylePart::Increment})
                {
                    MarkOption arrow(o);
                    arrow.rect = part(id);
                    if (arrow.rect.isEmpty())
                    {
                        continue;
                    }

                    const bool up      = id == StylePart::Decrement;
                    const bool enabled = o.states.testFlag(State::Enabled)
                                      && (up ? range->value > range->minimum : range->value < range->maximum);
                    arrow.element      = Primitive::Button;
                    arrow.direction    = horizontal ? (up ? Direction::Left : Direction::Right) :
                                                      (up ? Direction::Up : Direction::Down);
                    arrow.states.setFlag(State::Enabled, enabled);
                    arrow.states.setFlag(State::Focused, false);
                    arrow.states.setFlag(State::Hovered, enabled && o.hoveredPart == id);
                    arrow.states.setFlag(State::Pressed, enabled && o.pressedPart == id);
                    p.save();
                    p.intersectClipRect(arrow.rect);
                    drawPrimitive(p, Primitive::Button, arrow);
                    drawPrimitive(p, Primitive::Arrow, arrow);
                    p.restore();
                }

                piece.states.setFlag(State::Pressed,
                                     o.pressedPart == StylePart::Track || o.pressedPart == StylePart::Handle);
                piece.states.setFlag(State::Hovered, o.hoveredPart == StylePart::Track);
            }

            piece.rect = part(StylePart::Track);
            drawPrimitive(p, Primitive::Track, piece);
            if (control == Control::ProgressBar)
            {
                piece.rect = part(StylePart::Contents);
                drawPrimitive(p, Primitive::Progress, piece);
            }
            else
            {

                if (control == Control::Slider && range->maximum > range->minimum && range->value > range->minimum)
                {
                    const auto center = part(StylePart::Handle).center();
                    if (range->orientation == Orientation::Horizontal)
                    {
                        piece.rect.setWidth(center.x() - piece.rect.x());
                    }
                    else
                    {
                        piece.rect.setHeight(center.y() - piece.rect.y());
                    }

                    drawPrimitive(p, Primitive::Progress, piece);
                }

                piece.rect = part(StylePart::Handle);
                piece.states.setFlag(State::Hovered, o.hoveredPart == StylePart::Handle);
                drawPrimitive(p, Primitive::Handle, piece);
                focus(Primitive::Handle, piece.rect);
            }

            return;
        }

        case Control::Switch:
        {
            if (!text)
            {
                return;
            }

            const auto& palette = colors(o);
            const auto  track   = part(StylePart::Track);
            const auto  handle  = part(StylePart::Handle);
            const bool  enabled = o.states.testFlag(State::Enabled);
            const bool  checked = o.states.testFlag(State::Checked);
            const bool  active  = enabled && (o.states.testFlag(State::Hovered) || o.states.testFlag(State::Pressed));
            const auto  accent  = palette.accent.color(o.states);

            Box channel;
            channel.shape      = shape(Primitive::Track, track);
            channel.background = checked ? accent : palette.track;
            channel.border     = Pen(checked || active ? accent : palette.border, metric(Metric::BorderWidth));
            p.drawBox(track, channel);

            Box thumb;
            thumb.shape      = shape(Primitive::Handle, handle);
            thumb.background = checked ? palette.onAccent : !enabled ? palette.muted : active ? accent : palette.text;
            p.drawBox(handle, thumb);

            TextOption label = *text;
            label.rect       = part(StylePart::Contents);
            drawPrimitive(p, Primitive::Text, label);
            focus(Primitive::Track, track);
            return;
        }

        case Control::ComboBox:
        case Control::LineEdit:
        {
            const auto* field = styleOptionCast<FieldOption>(o);
            if (!field)
            {
                return;
            }

            drawPrimitive(p, Primitive::Field, o);
            if (control == Control::ComboBox)
            {
                detail::drawDropDown(*this, p, *field);
                return;
            }

            const Rect area = part(StylePart::Contents);

            if (area.isEmpty() || !field->text)
            {
                return;
            }

            const int  x       = area.x() - field->scroll;
            const bool focused = o.states.testFlag(State::Focused);
            p.save();
            p.intersectClipRect(area);
            if (focused && field->cursor != field->anchor)
            {
                p.fillRect(Rect(x + (std::min)(field->anchor, field->cursor),
                                area.y(),
                                std::abs(field->cursor - field->anchor),
                                area.height()),
                           colors(o).textSelection);
            }

            TextOption label(o);
            label.text = field->text;
            if (field->placeholder)
            {
                label.states.setFlag(State::Enabled, false);
            }

            label.rect = Rect(x, area.y(), (std::max)(area.width(), textSize(*field->text).width() + 1), area.height());
            drawPrimitive(p, Primitive::Text, label);
            if (focused)
            {
                const int height = (std::min)(area.height(), textSize("M").height());
                p.fillRect(Rect(x + field->cursor, area.y() + (area.height() - height) / 2, 1, height),
                           colors(o).caret);
            }

            p.restore();
            return;
        }

        default:
            return;
    }
}
} // namespace qotik

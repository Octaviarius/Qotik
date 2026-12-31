#include "SliderPosition.h"

#include <qotik/gui/Painter.h>
#include <qotik/widgets/ComboBox.h>
#include <qotik/widgets/WidgetWindow.h>
#include <system_error>
namespace qotik
{
ComboBox::ComboBox(Widget* parent)
    : Widget(parent)
{
    setFocusable(true);
}

ComboBox::~ComboBox()
{
    if (isOpen() && window())
    {
        try
        {
            window()->update();
        }
        catch (const std::system_error&)
        {
        }
    }
}

void ComboBox::setItems(std::vector<std::string> items)
{
    highlight(-1);
    labels = std::move(items);
    updateGeometry();
    setCurrentIndex(count() ? 0 : -1);
}

void ComboBox::setCurrentIndex(int index)
{
    if (index < -1 || index >= count())
    {
        throw std::out_of_range("Combo box index");
    }

    if (current == index)
    {
        return;
    }

    current = index;
    update();
    currentIndexChanged(index);
}

void ComboBox::paintEvent(Painter& p)
{
    style().drawControl(p, Control::ComboBox, styleOption());
}

Rect ComboBox::popupRect() const
{
    if (!isOpen() || !window())
    {
        return {};
    }

    const auto point  = mapToWindow({});
    const int  bottom = point.y() + size().height();
    const auto bounds = window()->size();
    const int  width  = (std::min)(size().width(), bounds.width());
    const int  left   = (std::max)(0, (std::min)(point.x(), bounds.width() - width));
    const int  wanted = (std::min)(8, count()) * rowHeight();
    const int  below  = bounds.height() - bottom;
    const bool up     = below < wanted && point.y() > below;
    const int  height = (std::min)(wanted, (up ? point.y() : below) / rowHeight() * rowHeight());
    return {left, up ? point.y() - height : bottom, width, height};
}

SliderOption ComboBox::popupBar(Rect area) const
{
    SliderOption bar;
    bar.orientation = Orientation::Vertical;
    bar.palette     = &palette();
    bar.states.setFlag(State::Enabled, isEnabled());
    bar.states.setFlag(State::Pressed, scrollPress != StylePart::None);
    bar.pressedPart = scrollPress;
    bar.page        = (std::max)(1, area.height() / rowHeight());
    bar.maximum     = (std::max)(0, count() - bar.page);
    bar.value       = (std::min)(first, bar.maximum);
    bar.value       = (std::max)(highlighted - bar.page + 1, (std::min)(bar.value, highlighted));
    if (bar.maximum > 0 && !area.isEmpty())
    {
        const int preferred = style().sizeFromContents(Control::ScrollBar, {}, bar).width();
        const int width     = (std::max)(0, (std::min)({preferred, area.width(), area.height()}));
        bar.rect            = {area.right() - width, area.y(), width, area.height()};
    }

    return bar;
}

void ComboBox::highlight(int index)
{
    highlighted = index;
    if (!isOpen())
    {
        scrollPress = StylePart::None;
    }

    if (window())
    {
        if (isOpen())
        {
            first = popupBar(popupRect()).value;
        }

        window()->update();
    }
}

void ComboBox::scrollTo(int row, const SliderOption& bar)
{
    first = (std::max)(0, (std::min)(bar.maximum, row));
    highlight(first + (highlighted - bar.value));
}

void ComboBox::paintPopup(Painter& p)
{
    const auto  area = popupRect();
    const auto  bar  = popupBar(area);
    StyleOption popup;
    initStyleOption(popup);
    popup.rect = area;
    style().drawPrimitive(p, Primitive::Popup, popup);

    p.save();
    p.intersectClipRect(area.adjusted(0, 0, -bar.rect.width(), 0));
    for (int i = bar.value; i < count() && i - bar.value < bar.page; ++i)
    {
        TextOption row(popup);
        row.rect = {area.x(), area.y() + (i - bar.value) * rowHeight(), area.width() - bar.rect.width(), rowHeight()};
        row.states.setFlag(State::Selected, i == highlighted);
        row.states.setFlag(State::Focused, false);
        row.text = &labels[i];
        style().drawControl(p, Control::Item, row);
    }

    p.restore();
    if (!bar.rect.isEmpty())
    {
        style().drawControl(p, Control::ScrollBar, bar);
    }
}

void ComboBox::mouseMoveEvent(const WidgetMouseEvent& e)
{
    if (!isOpen())
    {
        return;
    }

    const auto area  = popupRect();
    const auto point = mapToWindow(e.position);
    const auto bar   = popupBar(area);
    if (scrollPress != StylePart::None)
    {
        if (scrollPress != StylePart::Handle && scrollPress != StylePart::Track)
        {
            return;
        }

        const auto track  = style().partRect(Control::ScrollBar, StylePart::Track, bar);
        const auto thumb  = style().partRect(Control::ScrollBar, StylePart::Handle, bar);
        const int  travel = track.height() - thumb.height();
        if (travel > 0)
        {
            scrollTo(detail::sliderValue(double(point.y()) - track.y() - dragOffset, travel, 0, bar.maximum), bar);
        }

        return;
    }

    if (area.contains(point) && !bar.rect.contains(point))
    {
        const int row = bar.value + (point.y() - area.y()) / rowHeight();
        if (row != highlighted && row < count())
        {
            highlight(row);
        }
    }
}

void ComboBox::wheelEvent(const WidgetMouseEvent& e)
{
    if (!isOpen())
    {
        Widget::wheelEvent(e);
        return;
    }

    const auto bar   = popupBar(popupRect());
    const int  delta = e.wheelDelta > 0 ? -1 : e.wheelDelta < 0 ? 1 : 0;
    scrollTo(bar.value + delta, bar);
}

void ComboBox::mousePressEvent(const WidgetMouseEvent& e)
{
    if (e.button != MouseButton::Left || !count())
    {
        return;
    }

    const auto area  = popupRect();
    const auto point = mapToWindow(e.position);
    if (!area.contains(point))
    {
        highlight(isOpen() ? -1 : (std::max)(0, current));
        return;
    }

    const auto bar = popupBar(area);
    if (bar.rect.contains(point))
    {
        const auto part  = style().hitTest(Control::ScrollBar, point, bar);
        const auto thumb = style().partRect(Control::ScrollBar, StylePart::Handle, bar);
        scrollPress      = part;
        if (part == StylePart::Decrement || part == StylePart::Increment)
        {
            scrollTo(bar.value + (part == StylePart::Decrement ? -1 : 1), bar);
        }
        else if (part == StylePart::Handle)
        {
            dragOffset = point.y() - thumb.y();
            window()->update();
        }
        else if (part == StylePart::Track)
        {
            dragOffset = thumb.height() / 2;
            mouseMoveEvent(e);
        }

        return;
    }

    const int index = bar.value + (point.y() - area.y()) / rowHeight();
    highlight(-1);
    setCurrentIndex(index);
}

void ComboBox::mouseReleaseEvent(const WidgetMouseEvent& event)
{
    if (event.button == MouseButton::Left)
    {
        mouseCancelEvent();
    }
}

void ComboBox::mouseCancelEvent()
{
    if (scrollPress != StylePart::None)
    {
        scrollPress = StylePart::None;
        if (window())
        {
            window()->update();
        }
    }
}

void ComboBox::focusOutEvent()
{
    if (isOpen())
    {
        highlight(-1);
    }
}

void ComboBox::keyPressEvent(const KeyEvent& e)
{
    if (!count())
    {
        return;
    }

    if (e.key == KeyEvent::Escape)
    {
        highlight(-1);
    }
    else if (e.key == KeyEvent::Enter || e.key == KeyEvent::Space)
    {
        if (isOpen())
        {
            int row = highlighted;
            highlight(-1);
            setCurrentIndex(row);
        }
        else
        {
            highlight((std::max)(0, current));
        }
    }
    else if (e.key == KeyEvent::Down || e.key == KeyEvent::Up)
    {
        int next = (isOpen() ? highlighted : current) + (e.key == KeyEvent::Down ? 1 : -1);
        next     = (std::max)(0, (std::min)(count() - 1, next));
        if (isOpen())
        {
            highlight(next);
        }
        else
        {
            setCurrentIndex(next);
        }
    }
}
} // namespace qotik

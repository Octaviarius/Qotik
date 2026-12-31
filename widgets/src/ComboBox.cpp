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

void ComboBox::highlight(int index)
{
    highlighted = index;
    if (!window())
    {
        return;
    }

    if (isOpen())
    {
        const int rows = (std::max)(1, popupRect().height() / rowHeight());
        first          = (std::max)(0, (std::min)(first, count() - rows));
        first          = (std::max)(index - rows + 1, (std::min)(first, index));
    }

    window()->update();
}

void ComboBox::paintPopup(Painter& p)
{

    const auto  area = popupRect();
    StyleOption popup;
    initStyleOption(popup);
    popup.rect = area;
    style().drawPrimitive(p, Primitive::Popup, popup);
    for (int i = first; i < count() && i - first < area.height() / rowHeight(); ++i)
    {
        TextOption row(popup);
        row.rect = {area.x(), area.y() + (i - first) * rowHeight(), area.width(), rowHeight()};
        row.states.setFlag(State::Selected, i == highlighted);
        row.states.setFlag(State::Focused, false);
        row.text = &labels[i];
        style().drawControl(p, Control::Item, row);
    }
}

void ComboBox::mouseMoveEvent(const WidgetMouseEvent& e)
{
    const auto area  = popupRect();
    const auto point = mapToWindow(e.position);
    if (area.contains(point))
    {
        const int row = first + (point.y() - area.y()) / rowHeight();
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

    const int rows  = (std::max)(1, popupRect().height() / rowHeight());
    const int delta = e.wheelDelta > 0 ? -1 : e.wheelDelta < 0 ? 1 : 0;
    const int next  = (std::max)(0, (std::min)(count() - rows, first + delta));
    highlight((std::min)(count() - 1, (std::max)(0, highlighted + next - first)));
    first = next;
}

void ComboBox::mousePressEvent(const WidgetMouseEvent& e)
{
    if (e.button != MouseButton::Left || !count())
    {
        return;
    }

    if (popupRect().contains(mapToWindow(e.position)))
    {
        mouseMoveEvent(e);
        int index = highlighted;
        highlight(-1);
        setCurrentIndex(index);
    }
    else
    {
        highlight(isOpen() ? -1 : (std::max)(0, current));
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

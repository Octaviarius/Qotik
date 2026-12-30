#include <cmath>
#include <qotik/widgets/Slider.h>
namespace qotik
{
Slider::Slider(Widget* parent, Orientation direction)
    : RangeWidget(parent)
    , m_direction(direction)
{
    setFocusable(true);
}

Size Slider::sizeHint() const
{
    const int side = style().metrics.indicatorSize;
    return m_direction == Orientation::Horizontal ? Size(120, side) : Size(side, 120);
}

int Slider::handleLength() const
{
    return (std::min)(style().metrics.indicatorSize, (std::min)(size().width(), size().height()));
}

Rect Slider::handleRect() const
{
    const int extent = handleLength();
    const int offset = static_cast<int>(std::round((length() - extent) * fraction()));
    const int side   = (std::min)(extent, (std::min)(size().width(), size().height()));
    if (m_direction == Orientation::Horizontal)
    {
        return {offset, (size().height() - side) / 2, extent, side};
    }

    return {(size().width() - side) / 2, offset, side, extent};
}

Rect Slider::trackRect() const
{
    const int side = (std::min)(6, (std::min)(size().width(), size().height()));
    if (m_direction == Orientation::Horizontal)
    {
        return {0, (size().height() - side) / 2, length(), side};
    }

    return {(size().width() - side) / 2, 0, side, length()};
}

PartId Slider::hitTest(Point p) const
{
    if (style().contains(Primitive::Handle, handleRect(), p))
    {
        return Handle;
    }

    if (style().contains(Primitive::Track, trackRect(), p))
    {
        return Track;
    }

    return None;
}

void Slider::paintEvent(Painter& painter)
{
    const auto& s     = style();
    auto        flags = states();
    flags.setFlag(State::Hovered, hoveredPart() == Handle);
    s.drawTrack(painter, trackRect(), states());
    const auto thumb = handleRect();
    s.drawHandle(painter, thumb, flags);
    s.drawFocus(painter, thumb, flags, Primitive::Handle);
}

void Slider::mousePressEvent(const WidgetMouseEvent& event)
{
    if (event.button != MouseButton::Left)
    {
        return;
    }

    m_offset = event.part == Handle ? axis(event.position) - axis(handleRect().topLeft()) : handleLength() / 2;
    setState(State::Pressed, true);
    if (event.part == Track)
    {
        mouseMoveEvent(event);
    }
}

void Slider::mouseMoveEvent(const WidgetMouseEvent& event)
{
    const int travel = length() - handleLength();
    if (!states().testFlag(State::Pressed) || travel <= 0)
    {
        return;
    }

    const double pos = (std::max)(0., (std::min)(double(travel), double(axis(event.position)) - m_offset));
    setValue(static_cast<int>(std::round(minimum() + (double(maximum()) - minimum()) * (pos / travel))));
}

void Slider::mouseReleaseEvent(const WidgetMouseEvent& event)
{
    if (event.button == MouseButton::Left)
    {
        mouseCancelEvent();
    }
}

void Slider::keyPressEvent(const KeyEvent& event)
{
    switch (event.key)
    {
        case KeyEvent::Home:
            setValue(minimum());
            break;
        case KeyEvent::End:
            setValue(maximum());
            break;
        case KeyEvent::Left:
        case KeyEvent::Up:
            if (value() > minimum())
            {
                setValue(value() - 1);
            }

            break;
        case KeyEvent::Right:
        case KeyEvent::Down:
            if (value() < maximum())
            {
                setValue(value() + 1);
            }

            break;
    }
}

Slider::~Slider() = default;
} // namespace qotik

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
    return style().sizeFromContents(control(), {}, styleOption());
}

Rect Slider::handleRect() const
{
    return style().partRect(control(), Handle, styleOption());
}

PartId Slider::hitTest(Point p) const
{
    return style().hitTest(control(), p, styleOption());
}

void Slider::paintEvent(Painter& painter)
{
    style().drawControl(painter, control(), styleOption());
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

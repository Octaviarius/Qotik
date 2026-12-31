#include <algorithm>
#include <qotik/widgets/Button.h>

namespace qotik
{
Button::Button(Widget* parent)
    : Pressable(parent)
{
    text.changed.connect([this](const std::string&) { updateGeometry(); });
}

Size Button::sizeHint() const
{
    return style().sizeFromContents(Control::Button, style().textSize(text.value()), styleOption());
}

PartId Button::hitTest(Point point) const
{
    return style().hitTest(Control::Button, point, styleOption());
}

void Button::paintEvent(Painter& painter)
{
    style().drawControl(painter, Control::Button, styleOption());
}

Button::~Button() = default;
} // namespace qotik

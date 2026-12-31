#include <algorithm>
#include <qotik/widgets/CheckBox.h>

namespace qotik
{
CheckBox::CheckBox(Widget* parent)
    : Pressable(parent)
{
    text.changed.connect([this](const std::string&) { updateGeometry(); });
    checked.changed.connect([this](bool on) { setState(State::Checked, on); });
}

Size CheckBox::sizeHint() const
{
    return style().sizeFromContents(control(), style().textSize(text.value()), styleOption());
}

void CheckBox::paintEvent(Painter& painter)
{
    style().drawControl(painter, control(), styleOption());
}

CheckBox::~CheckBox() = default;

PartId CheckBox::hitTest(Point point) const
{
    return style().hitTest(control(), point, styleOption());
}
} // namespace qotik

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
    const auto option = styleOption();
    return style().sizeFromContents(control(), style().labelSize(option), option);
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

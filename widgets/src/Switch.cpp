#include <qotik/widgets/Switch.h>

namespace qotik
{
Switch::Switch(Widget* parent)
    : Pressable(parent)
{
    text.changed.connect([this](const std::string&) { updateGeometry(); });
    checked.changed.connect([this](bool on) { setState(State::Checked, on); });
}

Switch::~Switch() = default;

Size Switch::sizeHint() const
{
    const auto option = styleOption();
    const auto label  = text.value().empty() ? Size() : style().labelSize(option);
    return style().sizeFromContents(Control::Switch, label, option);
}

PartId Switch::hitTest(Point point) const
{
    return style().hitTest(Control::Switch, point, styleOption());
}

void Switch::paintEvent(Painter& painter)
{
    style().drawControl(painter, Control::Switch, styleOption());
}
} // namespace qotik

#include <qotik/widgets/Label.h>

namespace qotik
{
Label::Label(Widget* parent)
    : Widget(parent)
{
    text.changed.connect([this](const std::string&) { updateGeometry(); });
    alignment.changed.connect([this](Alignment) { update(); });
}

Size Label::sizeHint() const
{
    return style().sizeFromContents(Control::Label, style().textSize(text.value()), styleOption());
}

void Label::paintEvent(Painter& painter)
{
    style().drawControl(painter, Control::Label, styleOption());
}

Label::~Label() = default;
} // namespace qotik

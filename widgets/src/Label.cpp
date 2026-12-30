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
    return style().textSize(text.value());
}

void Label::paintEvent(Painter& painter)
{
    style().drawText(painter, rect(), states(), text.value(), alignment.value());
}

Label::~Label() = default;
} // namespace qotik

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
    const auto& s     = style();
    const auto  label = s.textSize(text.value());
    const auto& m     = s.metrics;
    return {label.width() + 4 * m.padding, (std::max)(m.minimumHeight, label.height() + 2 * m.padding)};
}

PartId Button::hitTest(Point point) const
{
    return style().contains(Primitive::Button, rect(), point) ? Body : None;
}

void Button::paintEvent(Painter& painter)
{
    const auto& s     = style();
    const auto  flags = states();
    const int   pad   = s.metrics.padding;
    s.drawButton(painter, rect(), flags);
    s.drawText(painter, rect().adjusted(pad, 0, -pad, 0), flags, text.value(), Alignment::Center, TextRole::OnAccent);
    s.drawFocus(painter, rect(), flags, Primitive::Button);
}

Button::~Button() = default;
} // namespace qotik

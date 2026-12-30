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
    const auto& s     = style();
    const auto& m     = s.metrics;
    const auto  label = s.textSize(text.value());
    const int   gap   = text.value().empty() ? 0 : m.spacing;
    return {m.indicatorSize + gap + label.width(), (std::max)(m.indicatorSize, label.height())};
}

void CheckBox::paintEvent(Painter& painter)
{
    const auto& s     = style();
    const auto  flags = states();
    const int   side  = (std::min)(s.metrics.indicatorSize, (std::min)(rect().width(), rect().height()));
    const Rect  indicator(0, (rect().height() - side) / 2, side, side);
    s.drawIndicator(painter, indicator, flags, indicatorType());
    s.drawText(painter, rect().adjusted(side + s.metrics.spacing, 0, 0, 0), flags, text.value());
    s.drawFocus(painter,
                indicator,
                flags,
                indicatorType() == IndicatorType::Check ? Primitive::Indicator : Primitive::Handle);
}

CheckBox::~CheckBox() = default;
} // namespace qotik

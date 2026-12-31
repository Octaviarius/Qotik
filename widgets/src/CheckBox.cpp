#include <algorithm>
#include <qotik/widgets/CheckBox.h>

namespace qotik
{
CheckBox::CheckBox(Widget* parent)
    : Pressable(parent)
{
    text.changed.connect([this](const std::string&) { updateGeometry(); });
    checked.changed.connect([this](bool) { syncCheckState(); });
}

void CheckBox::setTristate(bool on)
{
    m_tristate = on && indicatorType() == IndicatorType::Check;
    if (!m_tristate && checkState() == CheckState::PartiallyChecked)
    {
        setChecked(true);
    }
}

void CheckBox::setCheckState(CheckState state)
{
    if (state == CheckState::PartiallyChecked)
    {
        if (indicatorType() != IndicatorType::Check)
        {
            return;
        }

        m_tristate = true;
    }

    m_partial = state == CheckState::PartiallyChecked;
    checked   = state != CheckState::Unchecked;

    // A partial-to-full transition or a blocked Boolean signal skips the property callback.
    syncCheckState();
}

void CheckBox::syncCheckState()
{
    const bool on = isChecked();
    m_partial     = on && m_partial;

    const auto previous = states();
    if (previous.testFlag(State::Checked) == on && previous.testFlag(State::PartiallyChecked) == m_partial)
    {
        return;
    }

    setState(State::Checked, on);
    setState(State::PartiallyChecked, m_partial);
    checkStateChanged(checkState());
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

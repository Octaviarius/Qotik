#include <qotik/widgets/RadioButton.h>

namespace qotik
{
RadioButton::RadioButton(RadioGroup& group, Widget* parent)
    : CheckBox(parent)
    , m_group(group)
{
    toggled.connect([this](bool on) {
        auto* previous = m_group.current;
        if (on)
        {
            m_group.current = this;
            if (previous && previous != this)
            {
                previous->setChecked(false);
            }
        }
        else if (previous == this)
        {
            m_group.current = nullptr;
        }
    });
}

RadioButton::~RadioButton()
{
    if (m_group.current == this)
    {
        m_group.current = nullptr;
    }
}
} // namespace qotik

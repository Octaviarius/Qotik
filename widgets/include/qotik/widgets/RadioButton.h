/**
 * \file
 * \brief Exclusive choices.
 */
#pragma once

#include <qotik/widgets/CheckBox.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

class RadioButton;
/** \brief A GUI-thread group with at most one checked button. Outlive all member buttons. */
class RadioGroup
{
public:
    /** \brief Starts without a selection. */
    RadioGroup() = default;
    /** \brief Returns the checked member, or null. */
    RadioButton* checkedButton() const noexcept
    {
        return current;
    }

private:
    RadioButton* current = nullptr;
    friend class RadioButton;
    QOTIK_DISABLE_COPY_MOVE(RadioGroup)
};

/** \brief Exclusive toggle with a round indicator. Repeated activation keeps the current choice. */
class RadioButton : public CheckBox
{
public:
    /** \brief Joins a group. \param group Borrowed group. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit RadioButton(RadioGroup& group, Widget* parent = nullptr);
    /** \brief Clears the group selection if necessary. */
    QOTIK_WIDGETS_EXPORT ~RadioButton() override;

protected:
    /** \brief Selects this choice. */
    void activate() override
    {
        setChecked(true);
    }

    /** \brief Returns a radio indicator. */
    IndicatorType indicatorType() const noexcept override
    {
        return IndicatorType::Radio;
    }

private:
    RadioGroup& m_group;
};

/** \} */
} // namespace qotik

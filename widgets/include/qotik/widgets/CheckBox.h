/**
 * \file
 * \brief Two-state and three-state selection control.
 */
#pragma once

#include <qotik/core/Property.h>
#include <qotik/widgets/Pressable.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Selection represented by a check box. */
enum class CheckState
{
    Unchecked,        /**< No selection. */
    PartiallyChecked, /**< A mixed selection, such as a group with some selected items. */
    Checked           /**< Full selection. */
};

/** \brief A GUI-thread text toggle with a shared hit area for the indicator and caption.
 *
 * Two states are available by default. With setTristate() enabled, clicks and
 * Space cycle through unchecked, partially checked and checked. Programmatic
 * changes never emit clicked. Keep the control alive during notification.
 *
 * \code{.cpp}
 * qotik::CheckBox group;
 * group.setCheckState(qotik::CheckState::PartiallyChecked);
 * group.toggle();
 * assert(group.checkState() == qotik::CheckState::Checked);
 * \endcode
 */
class CheckBox : public Pressable
{
public:
    /** \brief Creates an unchecked control. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit CheckBox(Widget* parent = nullptr);

    /** \brief Releases this control and its attached children. */
    QOTIK_WIDGETS_EXPORT ~CheckBox() override;

    Property<std::string> text;    /**< UTF-8 caption. */
    Property<bool>        checked; /**< True for partial or full selection. Assigning the same value does nothing. */
    Signal<bool>&         toggled = checked.changed; /**< Reports only changes to the Boolean selection. */

    /** \brief Reports each distinct selection, including transitions between partial and full.
     * Sent before external toggled observers and before clicked on a successful activation.
     */
    Signal<CheckState> checkStateChanged;

    /** \brief Sets the caption. \param value UTF-8 text. */
    void setText(const std::string& value)
    {
        text = value;
    }

    /** \brief Returns true for both partial and full selection. */
    bool isChecked() const noexcept
    {
        return checked.value();
    }

    /** \brief Chooses a definite state without clicking.
     * \param value True selects fully, including when the current selection is partial.
     */
    void setChecked(bool value)
    {
        setCheckState(value ? CheckState::Checked : CheckState::Unchecked);
    }

    /** \brief Returns whether activation cycles through three states. */
    bool isTristate() const noexcept
    {
        return m_tristate;
    }

    /** \brief Enables or disables the partial step. Radio buttons always remain two-state.
     * \param on False converts a partial selection to a full one, preserving isChecked().
     */
    QOTIK_WIDGETS_EXPORT void setTristate(bool on = true);

    /** \brief Returns the exact selection, independent of pointer and keyboard input. */
    CheckState checkState() const noexcept
    {
        if (!isChecked())
        {
            return CheckState::Unchecked;
        }

        return m_partial ? CheckState::PartiallyChecked : CheckState::Checked;
    }

    /** \brief Changes the selection without clicking, including when disabled.
     * \param state Selecting PartiallyChecked enables three states. Radio buttons ignore that value.
     */
    QOTIK_WIDGETS_EXPORT void setCheckState(CheckState state);

    /** \brief Advances through the enabled states without a click, even if input is disabled. */
    void toggle()
    {
        if (isTristate() && checkState() != CheckState::Checked)
        {
            setCheckState(isChecked() ? CheckState::Checked : CheckState::PartiallyChecked);
        }
        else
        {
            setChecked(!isChecked());
        }
    }

    /** \brief Returns the size of the indicator and caption with spacing. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;

    /** \brief Returns the indicator or caption region. \param point Local position. */
    QOTIK_WIDGETS_EXPORT PartId hitTest(Point point) const override;

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(control(), styleOption());
    }

    /** \brief Installs borrowed artwork and requests layout. Reinstall after modifying variants.
     * \param icon Must outlive its use. Null removes the icon.
     * \param size Logical dimensions. \param position Placement relative to text.
     */
    void setIcon(const Icon* icon, Size size = {16, 16}, IconPosition position = IconPosition::Left)
    {
        m_icon.source   = icon;
        m_icon.size     = size;
        m_icon.position = position;
        updateGeometry();
    }

    /** \brief Returns the current artwork and placement. */
    const IconPlacement& icon() const noexcept
    {
        return m_icon;
    }

protected:
    /** \brief Returns borrowed content and the current appearance. */
    TextOption styleOption() const
    {
        TextOption option;
        initStyleOption(option);
        option.icon = m_icon;
        option.text = &text.value();

        return option;
    }

    /** \brief Returns the control variant used for layout and painting. */
    Control control() const noexcept
    {
        return indicatorType() == IndicatorType::Check ? Control::CheckBox : Control::RadioButton;
    }

    /** \brief Returns the shape used for the indicator and its focus. */
    virtual IndicatorType indicatorType() const noexcept
    {
        return IndicatorType::Check;
    }

    /** \brief Toggles before clicked is emitted. */
    void activate() override
    {
        toggle();
    }

    /** \brief Draws the indicator, caption and focus. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;

private:
    void syncCheckState();

    IconPlacement m_icon;
    bool          m_tristate = false;
    bool          m_partial  = false;
};

/** \} */
} // namespace qotik

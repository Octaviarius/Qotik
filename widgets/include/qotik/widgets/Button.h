/**
 * \file
 * \brief Styled push buttons.
 */
#pragma once

#include <qotik/core/Property.h>
#include <qotik/widgets/Pressable.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A text action using the same button contour for painting and pointer input. */
class Button : public Pressable
{
public:
    /** \brief Creates an empty button. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit Button(Widget* parent = nullptr);

    /** \brief Releases this control and its attached children. */
    QOTIK_WIDGETS_EXPORT ~Button() override;

    Property<std::string> text; /**< UTF-8 caption. Updates request layout. */

    /** \brief Changes the caption. \param value UTF-8 text. */
    void setText(const std::string& value)
    {
        text = value;
    }

    /** \brief Returns text size plus padding and minimum height. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;

    /** \brief Returns Body inside the styled outline. \param point Local pixel. */
    QOTIK_WIDGETS_EXPORT PartId hitTest(Point point) const override;

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(Control::Button, styleOption());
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

    /** \brief Allows successive activations to latch and release this button.
     * Turning the mode off clears the checked state. \param on New mode. */
    void setCheckable(bool on)
    {
        checkable = on;
        if (!on)
        {
            setChecked(false);
        }
    }

    /** \brief Returns whether clicks toggle the button. */
    bool isCheckable() const noexcept
    {
        return checkable;
    }

    /** \brief Tests the persistent state independent of the current pointer press. */
    bool isChecked() const
    {
        return states().testFlag(State::Checked);
    }

    /** \brief Sets a checkable button without clicking. \param on New persistent state. */
    void setChecked(bool on)
    {
        if ((checkable || !on) && isChecked() != on)
        {
            setState(State::Checked, on);
            toggled(on);
        }
    }

    Signal<bool> toggled; /**< Emitted before clicked on a user toggle. */

protected:
    /** \brief Changes the latched state on successful activation. */
    void activate() override
    {
        if (checkable)
        {
            setChecked(!isChecked());
        }
    }

    /** \brief Returns borrowed content and the current appearance. */
    TextOption styleOption() const
    {
        TextOption option;
        initStyleOption(option);
        if (isChecked())
        {
            option.states.setFlag(State::Pressed, true);
        }

        option.icon = m_icon;
        option.text = &text.value();

        return option;
    }

    /** \brief Draws the surface, caption and focus ring. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;

private:
    bool          checkable = false;
    IconPlacement m_icon;
};

/** \} */
} // namespace qotik

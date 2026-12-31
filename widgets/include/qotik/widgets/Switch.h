/**
 * \file
 * \brief A two-position switch with an optional caption.
 */
#pragma once

#include <qotik/core/Property.h>
#include <qotik/widgets/Pressable.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A GUI-thread toggle with a sliding handle.
 *
 * Click the track or caption, or press Space while focused. A successful
 * activation emits toggled before clicked. Cancelling a press leaves the
 * value unchanged. Programmatic changes work even when input is disabled.
 */
class Switch : public Pressable
{
public:
    /** \brief Creates a switch in the off position. \param parent Optional owning widget. */
    QOTIK_WIDGETS_EXPORT explicit Switch(Widget* parent = nullptr);

    /** \brief Releases the switch and its attached children. */
    QOTIK_WIDGETS_EXPORT ~Switch() override;

    Property<std::string> text;                      /**< Optional UTF-8 caption. Changes request layout. */
    Property<bool>        checked;                   /**< Persistent on or off value. */
    Signal<bool>&         toggled = checked.changed; /**< Reports every change of the checked value exactly once. */

    /** \brief Changes the caption. \param value UTF-8 text, or empty to show just the switch. */
    void setText(const std::string& value)
    {
        text = value;
    }

    /** \brief Returns true when the switch is on, independently of any pending press. */
    bool isChecked() const noexcept
    {
        return checked.value();
    }

    /** \brief Updates the value without a click. \param on True to switch on. */
    void setChecked(bool on)
    {
        checked = on;
    }

    /** \brief Reverses the current value without a click. */
    void toggle()
    {
        setChecked(!isChecked());
    }

    /** \brief Returns the preferred size of the track and caption in the effective style. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;

    /** \brief Returns the handle, track, body or no hit. \param point Local pixel. */
    QOTIK_WIDGETS_EXPORT PartId hitTest(Point point) const override;

    /** \brief Returns the local paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(Control::Switch, styleOption());
    }

protected:
    /** \brief Returns the current state and borrowed caption for an immediate style call. */
    TextOption styleOption() const
    {
        TextOption option;
        initStyleOption(option);
        option.text = &text.value();

        return option;
    }

    /** \brief Toggles the value before clicked is emitted. */
    void activate() override
    {
        toggle();
    }

    /** \brief Delegates painting to the style. \param painter Borrowed local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
};

/** \} */
} // namespace qotik

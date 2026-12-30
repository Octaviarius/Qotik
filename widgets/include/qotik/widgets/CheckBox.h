/**
 * \file
 * \brief Two-state selection control.
 */
#pragma once

#include <qotik/core/Property.h>
#include <qotik/widgets/Pressable.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A text toggle. The indicator and caption share the whole clickable area.
 * Both user activation and property writes notify toggled once per change.
 */
class QOTIK_WIDGETS_EXPORT CheckBox : public Pressable
{
public:
    /** \brief Creates an unchecked control. \param parent Optional owner. */
    explicit CheckBox(Widget* parent = nullptr);

    Property<std::string> text;                      /**< UTF-8 caption. */
    Property<bool>        checked;                   /**< Persistent selection. */
    Signal<bool>&         toggled = checked.changed; /**< Alias for the checked property notification. */

    /** \brief Sets the caption. \param value UTF-8 text. */
    void setText(const std::string& value)
    {
        text = value;
    }

    /** \brief Returns the selection, independent of the current pointer state. */
    bool isChecked() const noexcept
    {
        return checked.value();
    }

    /** \brief Sets the selection without a click. \param value New state. */
    void setChecked(bool value)
    {
        checked = value;
    }

    /** \brief Reverses the selection even when input is disabled. */
    void toggle()
    {
        setChecked(!isChecked());
    }

    /** \brief Returns the size of the indicator and caption with spacing. */
    Size sizeHint() const override;

protected:
    /** \brief Toggles before clicked is emitted. */
    void activate() override
    {
        toggle();
    }

    /** \brief Draws the indicator, caption and focus. \param painter Local painter. */
    void paintEvent(Painter& painter) override;
};

/** \} */
} // namespace qotik

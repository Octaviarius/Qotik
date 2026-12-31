/**
 * \file
 * \brief Window keyboard bindings.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/gui/WindowEvents.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A GUI-thread binding for a modified key or a non-text key.
 * Retain the binding while it is installed. A window ignores expired bindings.
 * \code
 * auto save = std::make_shared<qotik::Shortcut>('S', true);
 * window.addShortcut(save);
 * save->activated.connect([] { saveDocument(); });
 * \endcode
 */
class Shortcut
{
public:
    /** \brief Binds a key with exact modifiers. Reserve plain printable keys for text.
     * \param key Uppercase ASCII or KeyEvent code. Zero disables matching.
     * \param control Require Ctrl. \param alt Require Alt. \param shift Require Shift.
     */
    explicit Shortcut(unsigned key, bool control = false, bool alt = false, bool shift = false)
        : m_key {key, false, shift, control, alt}
    {
    }

    /** \brief Returns whether this binding consumes a press, including repeats.
     * \param event Window key event.
     */
    bool matches(const KeyEvent& event) const noexcept
    {
        return enabled && m_key.key && m_key.key == event.key && m_key.control == event.control
            && m_key.alt == event.alt && m_key.shift == event.shift;
    }

    bool     enabled    = true;  /**< Enable matching on the GUI thread. */
    bool     autoRepeat = false; /**< Emit repeatedly while held. */
    Signal<> activated;          /**< Emitted on a matching press. */

private:
    KeyEvent m_key;
};

/** \} */
} // namespace qotik

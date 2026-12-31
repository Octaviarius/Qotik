/**
 * \file
 * \brief Synchronous window event payloads.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <qotik/gui/Rect.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Identifies the button whose state changed. */
enum class MouseButton
{
    None,   /**< Motion or scrolling. */
    Left,   /**< Primary button. */
    Middle, /**< Middle button. */
    Right   /**< Secondary button. */
};

/** \brief Reports mouse input relative to the client origin. */
struct MouseEvent
{
    Point       position;   /**< Client position, possibly outside the window while captured. */
    MouseButton button;     /**< Changed button, or MouseButton::None. */
    int         wheelDelta; /**< Vertical rotation in units of 120 per notch. */
};

/** \brief Reports a physical key transition. Letter and digit codes match uppercase ASCII. */
struct KeyEvent
{
    /** \brief Common key values shared across backends. */
    enum Code : unsigned
    {
        Backspace = 8,  /**< Delete the preceding character. */
        Enter     = 13, /**< Confirm input. */
        Escape    = 27, /**< Cancel input. */
        End       = 35, /**< Move to the end. */
        Home      = 36, /**< Move to the beginning. */
        Left      = 37, /**< Move left. */
        Up        = 38, /**< Move up. */
        Right     = 39, /**< Move right. */
        Down      = 40, /**< Move down. */
        Delete    = 46, /**< Delete the following character. */

        Tab   = 9,   /**< Traverse focus. */
        Space = 32,  /**< Activate the focused control. */
        F2    = 113, /**< Edit the current item. */
        F10   = 121, /**< Request a context menu with Shift. */
        Menu  = 93   /**< Open the context menu. */
    };

    unsigned key;     /**< Virtual key code, platform-specific for non-alphanumeric keys. */
    bool     repeat;  /**< True for a repeated press. */
    bool     shift;   /**< Shift modifier is held. */
    bool     control; /**< Control modifier is held. */
    bool     alt;     /**< Alt modifier is held. */
};

/** \brief Reports a change of keyboard focus. */
struct FocusEvent
{
    bool focused; /**< True on gaining focus. */
};

/** \brief Reports a change of drawable size, possibly to zero when minimized. */
struct ResizeEvent
{
    Size size; /**< New client dimensions. */
};

/** \brief Describes a coalesced request to repaint a client area. */
struct PaintEvent
{
    Rect rect; /**< Bounding rectangle of the damaged pixels in client coordinates. */
};

/** \brief Carries a close request, accepted by default. */
class CloseEvent
{
public:
    /** \brief Prevents this request from hiding the window. */
    void ignore() noexcept
    {
        m_accepted = false;
    }

    /** \brief Returns whether closing may proceed. */
    bool isAccepted() const noexcept
    {
        return m_accepted;
    }

private:
    bool m_accepted = true;
};

/** \} */
} // namespace qotik

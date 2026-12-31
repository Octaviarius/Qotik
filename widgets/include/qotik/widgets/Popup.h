/**
 * \file
 * \brief Focus-bound client overlays.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/WidgetWindow.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A single focused overlay drawn above the widget tree.
 * Attach to an owner for lifetime and style inheritance. Override paintPopup()
 * to draw in window coordinates. Mouse events use local coordinates.
 */
class Popup : public Widget
{
public:
    /** \brief Creates a closed overlay outside normal layout. \param owner Parent widget. */
    QOTIK_WIDGETS_EXPORT explicit Popup(Widget* owner);

    /** \brief Computes a clamped position above or below the anchor.
     * \param anchor Client rectangle. \param extent Desired size.
     * \param client Available client extent. \param step Round height down to whole rows.
     * \return Visible window rectangle, possibly empty.
     */
    QOTIK_WIDGETS_EXPORT static Rect place(Rect anchor, Size extent, Size client, int step = 1);

    /** \brief Shows and focuses the popup. \param anchor Client rectangle.
     * \param extent Requested size. \return False if detached, disabled or out of space.
     */
    QOTIK_WIDGETS_EXPORT bool open(Rect anchor, Size extent);

    /** \brief Closes an active popup. */
    void close()
    {
        clearFocus();
    }

    /** \brief Returns true while accepting popup input. */
    bool isOpen() const noexcept
    {
        return hasFocus();
    }

    /** \brief Returns the overlay bounds in client coordinates while open. */
    Rect popupRect() const override
    {
        return isOpen() ? Rect(mapToWindow({}), size()) : Rect();
    }

    Signal<> dismissed; /**< Emitted after focus leaves this popup. */

    /** \brief Releases this object and its owned resources. */
    QOTIK_WIDGETS_EXPORT ~Popup() override;

protected:
    /** \brief Draws the popup surface. \param painter Client painter. */
    QOTIK_WIDGETS_EXPORT void paintPopup(Painter& painter) override;

    /** \brief Closes the overlay and releases its layout area. */
    QOTIK_WIDGETS_EXPORT void focusOutEvent() override;

    /** \brief Handles Escape. \param event Window input. */
    void keyPressEvent(const KeyEvent& event) override
    {
        if (event.key == KeyEvent::Escape)
        {
            close();
        }
    }
};

/** \} */
} // namespace qotik

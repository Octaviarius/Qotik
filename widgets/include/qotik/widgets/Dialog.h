/**
 * \file
 * \brief Asynchronous decisions.
 */
#pragma once

#include <qotik/widgets/WidgetWindow.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A reusable window-modal dialog. Keep it alive until finished returns.
 * Use accept() or reject() to complete it. Destruction cancels silently.
 */
class Dialog : public WidgetWindow
{
public:
    /** \brief Starts a modal request without running an event loop.
     * \param parent Visible owner. \return True if the dialog was shown.
     */
    bool open(Window& parent)
    {
        return showModal(parent);
    }

    /** \brief Completes the visible request with a positive result. */
    void accept()
    {
        finish(true);
    }

    /** \brief Completes the visible request with a negative result. */
    void reject()
    {
        finish(false);
    }

    Signal<bool> finished; /**< Emitted once after input returns to the owner. */

protected:
    /** \brief Treats native close requests as rejection. \param event Close request. */
    void closeEvent(CloseEvent& event) override
    {
        event.ignore();
        reject();
    }

    /** \brief Rejects on Escape unless the focused control has an open popup.
     * \param event Input from the host.
     */
    void keyPressEvent(const KeyEvent& event) override
    {
        if (event.key == KeyEvent::Escape && !hasPopup())
        {
            reject();
        }
        else
        {
            WidgetWindow::keyPressEvent(event);
        }
    }

private:
    void finish(bool result)
    {
        if (!isVisible() || isBlocked())
        {
            return;
        }

        hide();
        finished(result);
    }
};

/** \} */
} // namespace qotik

/**
 * \file
 * \brief Shared pointer and keyboard activation.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Base for controls activated by a primary click or a keyboard shortcut.
 *
 * A physical gesture emits pressed once, then released even on cancellation.
 * Successful release calls click(), which runs activate() before clicked.
 * Keep the control alive during synchronous notification.
 */
class Pressable : public Widget
{
public:
    /** \brief Creates a focusable control. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit Pressable(Widget* parent = nullptr);

    /** \brief Releases this control and its attached children. */
    QOTIK_WIDGETS_EXPORT ~Pressable() override;

    /** \brief Returns false while a captured pointer is outside the active shape. */
    bool isPressed() const noexcept
    {
        return states().testFlag(State::Pressed);
    }

    /** \brief Activates an enabled control without synthesizing input events. */
    QOTIK_WIDGETS_EXPORT void click();

    Signal<> pressed;  /**< A physical press began. */
    Signal<> released; /**< A physical press ended. */
    Signal<> clicked;  /**< Activation completed. */

protected:
    /** \brief Performs control-specific work before clicked is emitted. */
    virtual void activate()
    {
    }

    /** \brief Returns whether activation is allowed in addition to the enabled state. */
    virtual bool canActivate() const
    {
        return true;
    }

    /** \brief Tests a shortcut, Space by default. \param event Initial key press. */
    virtual bool isActivationKey(const KeyEvent& event) const
    {
        return event.key == KeyEvent::Space && !event.alt && !event.control;
    }

    /** \brief Starts a primary press. \param event Local input. */
    QOTIK_WIDGETS_EXPORT void mousePressEvent(const WidgetMouseEvent& event) override;

    /** \brief Tracks the captured pointer. \param event Local input. */
    QOTIK_WIDGETS_EXPORT void mouseMoveEvent(const WidgetMouseEvent& event) override;

    /** \brief Completes the gesture only inside the shape. \param event Local input. */
    QOTIK_WIDGETS_EXPORT void mouseReleaseEvent(const WidgetMouseEvent& event) override;

    /** \brief Disarms the pointer after losing capture. */
    QOTIK_WIDGETS_EXPORT void mouseCancelEvent() override;

    /** \brief Removes pressed feedback on exit. */
    QOTIK_WIDGETS_EXPORT void leaveEvent() override;

    /** \brief Begins a non-repeated shortcut. \param event Key input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;

    /** \brief Completes the matching shortcut. \param event Key input. */
    QOTIK_WIDGETS_EXPORT void keyReleaseEvent(const KeyEvent& event) override;

    /** \brief Cancels pending activation when focus leaves. */
    QOTIK_WIDGETS_EXPORT void focusOutEvent() override;

    /** \brief Cancels without activation. Repeated calls have no effect. */
    QOTIK_WIDGETS_EXPORT void cancelPress();

    /** \brief Activates this control from its mnemonic. */
    void mnemonicEvent() override
    {
        click();
    }

private:
    enum class Source
    {
        Idle,
        Mouse,
        Keyboard
    };

    void beginPress(Source source);
    void endPress(bool accepted);

    Source   m_source = Source::Idle;
    unsigned m_key    = 0;
};

/** \} */
} // namespace qotik

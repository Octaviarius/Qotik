/**
 * \file
 * \brief Native window hosting one widget tree.
 */
#pragma once

#include <qotik/gui/Window.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A GUI-thread window with an owned root covering the client area.
 * Attach widgets to root(). Override layoutWidgets() to place them after a resize.
 */
class QOTIK_WIDGETS_EXPORT WidgetWindow : public Window
{
public:
    /** \brief Creates a hidden native host and its root. */
    WidgetWindow();

    /** \brief Destroys the tree before releasing the native window. */
    ~WidgetWindow() override;

    /** \brief Returns the permanent root. Do not delete it or change its bounds. */
    Widget& root() noexcept
    {
        return m_root;
    }

    /** \brief Picks the uppermost visible and enabled target from front to back.
     * \param point Position in client pixels. \return Borrowed widget and local part, or a null hit.
     */
    HitResult widgetAt(Point point)
    {
        return m_root.pick(point);
    }

    /** \brief Returns the borrowed target of the current pointer gesture, or null. */
    Widget* mouseGrabber() const noexcept
    {
        return m_capture;
    }

    /** \brief Returns the borrowed keyboard target or null. */
    Widget* focusWidget() const noexcept
    {
        return m_focus;
    }

protected:
    /** \brief Places children after the root has been resized. */
    virtual void layoutWidgets()
    {
    }

    /** \brief Paints the damaged part of the tree. \param event Window damage. */
    void paintEvent(const PaintEvent& event) override final;

    /** \brief Routes a press. \param event Window input. */
    void mousePressEvent(const MouseEvent& event) override;
    /** \brief Routes a release. \param event Window input. */
    void mouseReleaseEvent(const MouseEvent& event) override;
    /** \brief Routes motion. \param event Window input. */
    void mouseMoveEvent(const MouseEvent& event) override;
    /** \brief Routes scrolling. \param event Window input. */
    void wheelEvent(const MouseEvent& event) override;
    /** \brief Clears pointer feedback on leaving the host. */
    void mouseLeaveEvent() override;

    /** \brief Cancels the current drag after losing the native grab. */
    void mouseCaptureLostEvent() override;

    /** \brief Cancels pending input on deactivation. \param event Window focus transition. */
    void focusEvent(const FocusEvent& event) override;

    /** \brief Routes keys and traverses focus on Tab. \param event Window input. */
    void keyPressEvent(const KeyEvent& event) override;

    /** \brief Routes key releases. \param event Window input. */
    void keyReleaseEvent(const KeyEvent& event) override;

private:
    void resizeEvent(const ResizeEvent& event) override final;
    friend class Widget;
    using MouseHandler = void (Widget::*)(const WidgetMouseEvent&);
    void    route(const MouseEvent& event, MouseHandler handler);
    void    hover(HitResult hit);
    void    forget(Widget& branch, bool notify);
    Widget* m_hover = nullptr;

    Widget*     m_capture = nullptr;
    MouseButton m_button  = MouseButton::None;

    void    changeFocus(Widget* target);
    Widget* m_focus = nullptr;

    struct Traversal;
    void visit(Widget& node, Traversal& order);

    static WidgetWindow*& firstWindow() noexcept;
    WidgetWindow*         m_next = nullptr;

    bool m_layoutPending = true;
    void requestLayout();

    Widget m_root;
};

/** \} */
} // namespace qotik

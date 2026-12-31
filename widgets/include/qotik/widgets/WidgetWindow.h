/**
 * \file
 * \brief Native window hosting one widget tree.
 */
#pragma once
#include <memory>
#include <qotik/core/Signal.h>
#include <qotik/gui/Window.h>
#include <qotik/widgets/Shortcut.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A GUI-thread window with an owned root covering the client area.
 * Attach widgets to root(). Override layoutWidgets() to place them after a resize.
 */
class WidgetWindow : public Window
{
public:
    /** \brief Creates a hidden native host and its root. */
    QOTIK_WIDGETS_EXPORT WidgetWindow();

    /** \brief Destroys the tree before releasing the native window. */
    QOTIK_WIDGETS_EXPORT ~WidgetWindow() override;

    /** \brief Returns the permanent root. Do not delete it or change its bounds. */
    Widget& root() noexcept
    {
        return m_root;
    }

    /** \brief Picks the uppermost visible and enabled target from front to back.
     * \param point Position in client pixels. \return Borrowed widget and local part, or a null hit.
     */
    QOTIK_WIDGETS_EXPORT HitResult widgetAt(Point point);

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

    /** \brief Registers a weak binding. The first enabled match wins.
     * \param shortcut Binding to observe until the last owner releases it.
     */
    QOTIK_WIDGETS_EXPORT void addShortcut(const std::shared_ptr<Shortcut>& shortcut);

    /** \brief Stops observing one binding. \param shortcut Binding to remove. */
    QOTIK_WIDGETS_EXPORT void removeShortcut(const std::shared_ptr<Shortcut>& shortcut);

    /** \brief Paints the client, widget tree and popup into an existing painter.
     * Finishes pending layout and restores the painter state. Call on the GUI thread
     * outside a paint callback. The target can be an offscreen Image.
     * \param painter Borrowed painter with the desired client origin and scale.
     */
    QOTIK_WIDGETS_EXPORT void render(Painter& painter);

    /** \brief Returns whether this window is displaying a hover hint. */
    bool isToolTipVisible() const noexcept
    {
        return m_tipVisible;
    }

    /** \brief Unhandled context request with the borrowed target and client position. */
    Signal<Widget*, Point> contextMenuRequested;

    /** \brief Returns whether the keyboard target has an open overlay. */
    bool hasPopup() const
    {
        return m_focus && !m_focus->popupRect().isEmpty();
    }

protected:
    /** \brief Maps the focus widget's composition anchor into window coordinates. */
    QOTIK_WIDGETS_EXPORT Rect inputMethodRect() const override;
    /** \brief Delivers text to the focus widget. \param text UTF-8 input. */
    QOTIK_WIDGETS_EXPORT void textInputEvent(const std::string& text) override;

    /** \brief Places children after the root has been resized. */
    virtual void layoutWidgets()
    {
    }

    /** \brief Paints the damaged part of the tree. \param event Window damage. */
    QOTIK_WIDGETS_EXPORT void paintEvent(const PaintEvent& event) override final;

    /** \brief Routes a press. \param event Window input. */
    QOTIK_WIDGETS_EXPORT void mousePressEvent(const MouseEvent& event) override;
    /** \brief Routes a release. \param event Window input. */
    QOTIK_WIDGETS_EXPORT void mouseReleaseEvent(const MouseEvent& event) override;
    /** \brief Routes motion. \param event Window input. */
    QOTIK_WIDGETS_EXPORT void mouseMoveEvent(const MouseEvent& event) override;
    /** \brief Routes scrolling. \param event Window input. */
    QOTIK_WIDGETS_EXPORT void wheelEvent(const MouseEvent& event) override;
    /** \brief Clears pointer feedback on leaving the host. */
    QOTIK_WIDGETS_EXPORT void mouseLeaveEvent() override;

    /** \brief Cancels the current drag after losing the native grab. */
    QOTIK_WIDGETS_EXPORT void mouseCaptureLostEvent() override;

    /** \brief Cancels pending input on deactivation. \param event Window focus transition. */
    QOTIK_WIDGETS_EXPORT void focusEvent(const FocusEvent& event) override;

    /** \brief Routes keys and traverses focus on Tab. \param event Window input. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;

    /** \brief Routes key releases. \param event Window input. */
    QOTIK_WIDGETS_EXPORT void keyReleaseEvent(const KeyEvent& event) override;

private:
    QOTIK_WIDGETS_EXPORT void resizeEvent(const ResizeEvent& event) override final;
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

    static Widget* mnemonicTarget(Widget& node, unsigned key);

    void context(Widget* target, Point point);

    struct Traversal;
    void visit(Widget& node, Traversal& order);

    bool m_layoutPending = true;
    void requestLayout();

    std::vector<std::weak_ptr<Shortcut>> m_shortcuts;

    struct ToolTip;
    std::unique_ptr<ToolTip> m_tip;
    bool                     m_tipVisible = false;
    void                     hideTip();
    void                     paintTip(Painter& painter);

    Widget m_root;
};

/** \} */
} // namespace qotik

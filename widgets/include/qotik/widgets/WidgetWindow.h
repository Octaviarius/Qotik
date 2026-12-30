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

protected:
    /** \brief Places children after the root has been resized. */
    virtual void layoutWidgets()
    {
    }

    /** \brief Paints the damaged part of the tree. \param event Window damage. */
    void paintEvent(const PaintEvent& event) override final;

private:
    void   resizeEvent(const ResizeEvent& event) override final;
    Widget m_root;
};

/** \} */
} // namespace qotik

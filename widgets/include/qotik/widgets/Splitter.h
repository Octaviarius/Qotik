/**
 * \file
 * \brief Resizable panes.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Two panes with a draggable divider. Nest splitters for more panes. */
class Splitter : public Widget
{
public:
    /** \brief Starts with equal panes. \param parent Owner. \param axis Direction of growth. */
    QOTIK_WIDGETS_EXPORT explicit Splitter(Widget* parent = nullptr, Orientation axis = Orientation::Horizontal);

    /** \brief Returns the left or upper container. */
    Widget& first() noexcept
    {
        return m_first;
    }

    /** \brief Returns the right or lower container. */
    Widget& second() noexcept
    {
        return m_second;
    }

    /** \brief Returns the actual divider area in local pixels. */
    Rect handleRect() const noexcept
    {
        return m_handle;
    }

    /** \brief Sets the desired first pane size. \param value Pixels clamped to available space. */
    QOTIK_WIDGETS_EXPORT void setPosition(int value);
    /** \brief Returns the preferred combined pane dimensions. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;
    Signal<int>               moved; /**< First pane extent after an explicit move. */
    /** \brief Releases this object and its owned resources. */
    QOTIK_WIDGETS_EXPORT ~Splitter() override;

protected:
    /** \brief Preserves the split ratio. \param event New extent. */
    void resizeEvent(const ResizeEvent& event) override
    {
        (void)event;
        arrange();
    }

    /** \brief Draws the divider. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
    /** \brief Remembers the grab position. \param event Local press. */
    void mousePressEvent(const WidgetMouseEvent& event) override
    {
        if (event.button == MouseButton::Left && m_handle.contains(event.position))
        {
            m_offset = along(event.position) - along(m_handle.topLeft());
        }
    }

    /** \brief Resizes the panes. \param event Captured move. */
    void mouseMoveEvent(const WidgetMouseEvent& event) override
    {
        if (m_offset >= 0)
        {
            setPosition(along(event.position) - m_offset);
        }
    }

    /** \brief Ends a drag. \param event Captured release. */
    void mouseReleaseEvent(const WidgetMouseEvent& event) override
    {
        (void)event;
        m_offset = -1;
    }

    /** \brief Cancels a drag. */
    void mouseCancelEvent() override
    {
        m_offset = -1;
    }

    /** \brief Moves the handle with arrows. \param event Focused input. */
    void keyPressEvent(const KeyEvent& event) override
    {
        const int position = along(m_handle.topLeft());
        if (event.key == (m_horizontal ? KeyEvent::Left : KeyEvent::Up))
        {
            setPosition(position - 8);
        }

        if (event.key == (m_horizontal ? KeyEvent::Right : KeyEvent::Down))
        {
            setPosition(position + 8);
        }
    }

private:
    int along(Point p) const
    {
        return m_horizontal ? p.x() : p.y();
    }

    QOTIK_WIDGETS_EXPORT void arrange();
    Widget                    m_first {this}, m_second {this};
    bool                      m_horizontal;
    Rect                      m_handle;
    double                    m_ratio  = .5;
    int                       m_offset = -1;
};

/** \} */
} // namespace qotik

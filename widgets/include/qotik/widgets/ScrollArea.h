/**
 * \file
 * \brief Scrollable content.
 */
#pragma once

#include <qotik/widgets/ScrollBar.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A clipped child viewport with automatically visible horizontal and vertical bars.
 * Attach content children to content() and set their total extent using setContentSize(). */
class ScrollArea : public Widget
{
public:
    /** \brief Creates an empty area. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit ScrollArea(Widget* parent = nullptr);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~ScrollArea() override;

    /** \brief Returns the owned scrollable container. */
    Widget& content() noexcept
    {
        return m_content;
    }

    /** \brief Sets the scrollable extent. \param extent Nonnegative dimensions. */
    QOTIK_WIDGETS_EXPORT void setContentSize(Size extent);
    /** \brief Returns the horizontal bar. */
    ScrollBar& horizontalBar() noexcept
    {
        return m_horizontal;
    }

    /** \brief Returns the vertical bar. */
    ScrollBar& verticalBar() noexcept
    {
        return m_vertical;
    }

    /** \brief Returns a default viewport preference. */
    Size sizeHint() const override
    {
        return {160, 120};
    }

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        StyleOption option;
        initStyleOption(option);
        return style().visualBounds(Control::ScrollArea, option);
    }

    /** \brief Fits the content to the viewport while preserving its preferred size.
     * \param enabled True to recompute on layout. Explicit setContentSize() disables fitting.
     */
    void setAutoFit(bool enabled)
    {
        m_fit = enabled;
        arrange();
        updateGeometry();
    }

    /** \brief Returns whether automatic sizing is active. */
    bool autoFit() const noexcept
    {
        return m_fit;
    }

protected:
    /** \brief Draws the viewport background. \param painter Local painter. */
    void paintEvent(Painter& painter) override
    {
        StyleOption option;
        initStyleOption(option);
        style().drawControl(painter, Control::ScrollArea, option);
    }

    /** \brief Recomputes bar geometry when inherited metrics change. */
    void styleChangeEvent() override
    {
        arrange();
    }

    /** \brief Recomputes available page sizes. \param event New size. */
    void resizeEvent(const ResizeEvent& event) override
    {
        (void)event;
        arrange();
    }

    /** \brief Routes scrolling to the available axis. \param event Wheel input. */
    QOTIK_WIDGETS_EXPORT void wheelEvent(const WidgetMouseEvent& event) override;

    /** \brief Remeasures the content after a layout request. */
    void layoutEvent() override
    {
        if (m_fit)
        {
            arrange();
        }
    }

private:
    bool m_fit = false;

    QOTIK_WIDGETS_EXPORT void arrange();
    void                      reposition();
    Widget                    m_viewport {this};
    Widget                    m_content {&m_viewport};
    ScrollBar                 m_horizontal {this, Orientation::Horizontal};
    ScrollBar                 m_vertical {this};
};

/** \} */
} // namespace qotik

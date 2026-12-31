/**
 * \file
 * \brief Proportional scroll thumbs.
 */
#pragma once

#include <qotik/widgets/Slider.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A slider whose thumb reflects the visible fraction of the content.
 * The end buttons change the value by one unit. Dragging uses the track between them.
 */
class ScrollBar : public Slider
{
public:
    /** \brief Creates a scroll bar. \param parent Owner. \param direction Axis. */
    QOTIK_WIDGETS_EXPORT explicit ScrollBar(Widget* parent = nullptr, Orientation direction = Orientation::Vertical);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~ScrollBar() override;

    /** \brief Sets the visible page length in value units. \param page Nonnegative length. */
    void setPageSize(int page)
    {
        m_page = (std::max)(0, page);
        update();
    }

    /** \brief Returns visible units. */
    int pageSize() const noexcept
    {
        return m_page;
    }

    /** \brief Scrolls by wheel units. \param delta Signed rotation, 120 per notch. */
    QOTIK_WIDGETS_EXPORT void scroll(int delta);

protected:
    /** \brief Returns the scroll bar style ID. */
    Control control() const noexcept override
    {
        return Control::ScrollBar;
    }

    /** \brief Adds the visible page extent. */
    SliderOption styleOption() const override
    {
        auto option = Slider::styleOption();
        option.page = m_page;
        return option;
    }

    /** \brief Scrolls by wheel. \param event Wheel input. */
    void wheelEvent(const WidgetMouseEvent& event) override
    {
        scroll(event.wheelDelta);
    }

private:
    int m_page      = 10;
    int m_remainder = 0;
};

/** \} */
} // namespace qotik

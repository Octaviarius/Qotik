/**
 * \file
 * \brief Page navigation.
 */
#pragma once

#include <cstdint>
#include <qotik/core/Signal.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A strip of text-sized tabs. Use the wheel or arrow buttons to navigate overflow. */
class TabBar : public Widget
{
public:
    /** \brief Creates an empty strip. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit TabBar(Widget* parent = nullptr);

    /** \brief Appends a caption. \param text UTF-8 label. \return New index or -1 at the part limit. */
    QOTIK_WIDGETS_EXPORT int addTab(const std::string& text);
    /** \brief Removes a tab if present. \param index Zero-based tab. */
    QOTIK_WIDGETS_EXPORT void removeTab(int index);
    /** \brief Returns the number of tabs. */
    int count() const noexcept
    {
        return int(m_labels.size());
    }

    /** \brief Returns the selected index or -1 when empty. */
    int currentIndex() const noexcept
    {
        return m_current;
    }

    /** \brief Selects an existing tab. \param index Out-of-range positions are ignored. */
    QOTIK_WIDGETS_EXPORT void setCurrentIndex(int index);
    /** \brief Returns a tab's local bounds. \param index Invalid indices return an empty rectangle. */
    QOTIK_WIDGETS_EXPORT Rect tabRect(int index) const;
    /** \brief Returns the tab index plus one, Previous, Next or None. \param point Local point. */
    QOTIK_WIDGETS_EXPORT PartId hitTest(Point point) const override;
    /** \brief Returns preferred strip dimensions. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;
    Signal<int>               currentChanged; /**< New index after selection, or -1 when emptied. */
    /** \brief Navigation buttons displayed when the strip overflows. */
    enum Navigation : PartId
    {
        Previous = 65534, /**< Select the preceding tab. */
        Next     = 65535  /**< Select the next tab. */
    };

    /** \brief Releases this object and its owned resources. */
    QOTIK_WIDGETS_EXPORT ~TabBar() override;

protected:
    /** \brief Draws the tabs. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
    /** \brief Selects the pressed tab. \param event Pointer press. */
    void mousePressEvent(const WidgetMouseEvent& event) override
    {
        if (event.button == MouseButton::Left)
        {
            setCurrentIndex(event.part == Previous ? m_current - 1 :
                            event.part == Next     ? m_current + 1 :
                                                     int(event.part) - 1);
        }
    }

    /** \brief Navigates the strip. \param event Focused key press. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;

    /** \brief Keeps the selected tab visible. \param event New size. */
    void resizeEvent(const ResizeEvent& event) override
    {
        (void)event;
        arrange();
    }

    /** \brief Remeasures captions when the inherited font changes. */
    void styleChangeEvent() override
    {
        m_widths.clear();
        m_total = 0;
        arrange();
    }

    /** \brief Moves between tabs. \param event Wheel delta in notches of 120. */
    void wheelEvent(const WidgetMouseEvent& event) override
    {
        m_wheel         += event.wheelDelta;
        const int steps  = m_wheel / 120;
        m_wheel         %= 120;
        if (steps)
        {
            setCurrentIndex((std::max)(0, (std::min)(count() - 1, m_current - steps)));
        }
    }

private:
    void                      measure() const;
    mutable std::vector<int>  m_widths;
    mutable std::int64_t      m_total = 0;
    QOTIK_WIDGETS_EXPORT void arrange();
    int                       m_first = 0, m_wheel = 0, m_button = 0;
    std::vector<Rect>         m_bounds;
    int                       m_current = -1;
    std::vector<std::string>  m_labels;
};

/** \} */
} // namespace qotik

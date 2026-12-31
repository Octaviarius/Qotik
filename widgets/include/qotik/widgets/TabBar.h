/**
 * \file
 * \brief Page navigation.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A strip of equal-width tabs selected by click, Home, End or arrow keys. */
class TabBar : public Widget
{
public:
    /** \brief Creates an empty strip. \param parent Optional owner. */
    explicit TabBar(Widget* parent = nullptr)
        : Widget(parent)
    {
        setFocusable(true);
    }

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
    /** \brief Returns the tab index plus one, or None. \param point Local point. */
    QOTIK_WIDGETS_EXPORT PartId hitTest(Point point) const override;
    /** \brief Returns preferred strip dimensions. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;
    Signal<int>               currentChanged; /**< New index after selection, or -1 when emptied. */
protected:
    /** \brief Draws the tabs. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
    /** \brief Selects the pressed tab. \param event Pointer press. */
    void mousePressEvent(const WidgetMouseEvent& event) override
    {
        if (event.button == MouseButton::Left)
        {
            setCurrentIndex(int(event.part) - 1);
        }
    }

    /** \brief Navigates the strip. \param event Focused key press. */
    QOTIK_WIDGETS_EXPORT void keyPressEvent(const KeyEvent& event) override;

private:
    int                      m_current = -1;
    std::vector<std::string> m_labels;
};

/** \} */
} // namespace qotik

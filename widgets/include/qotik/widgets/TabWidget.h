/**
 * \file
 * \brief Tabbed containers.
 */
#pragma once

#include <qotik/widgets/StackedWidget.h>
#include <qotik/widgets/TabBar.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Binds a tab strip to stacked pages. Detach pages through takeTab()
 * before reusing them. Keep pages alive while attached.
 */
class TabWidget : public Widget
{
public:
    /** \brief Creates an empty container. \param parent Owner. */
    explicit TabWidget(Widget* parent = nullptr)
        : Widget(parent)
    {
        setLayout<BoxLayout>(Orientation::Vertical, 8);
        SizePolicy fixed;
        fixed.vertical = Policy::Fixed;
        m_bar.setSizePolicy(fixed);
        m_bar.currentChanged.connect([this](int index) {
            m_pages.setCurrentIndex(index);
            currentChanged(index);
        });
    }

    /** \brief Adds a page. \param page Adopted widget. \param caption Tab label.
     * \return New position or -1 if rejected.
     */
    int addTab(Widget& page, const std::string& caption)
    {
        const int index = m_pages.addPage(page);
        if (index < 0)
        {
            return -1;
        }

        if (m_bar.addTab(caption) < 0)
        {
            m_pages.takePage(index);
            return -1;
        }

        return index;
    }

    /** \brief Removes a tab and transfers the hidden page to the caller.
     * \param index Position. \return Detached page or null.
     */
    Widget* takeTab(int index)
    {
        auto* item = m_pages.takePage(index);
        if (item)
        {
            m_bar.removeTab(index);
        }

        return item;
    }

    /** \brief Returns the number of tabs. */
    int count() const noexcept
    {
        return m_bar.count();
    }

    /** \brief Returns a borrowed page or null. \param index Zero-based position. */
    Widget* page(int index) const noexcept
    {
        return m_pages.page(index);
    }

    /** \brief Returns the active tab index or -1. */
    int currentIndex() const noexcept
    {
        return m_bar.currentIndex();
    }

    /** \brief Selects a tab if present. \param index Position to activate. */
    void setCurrentIndex(int index)
    {
        m_bar.setCurrentIndex(index);
    }

    /** \brief Returns the strip for geometry queries. */
    const TabBar& tabBar() const noexcept
    {
        return m_bar;
    }

    Signal<int> currentChanged; /**< New selection index, or -1 for no pages. */
private:
    TabBar        m_bar {this};
    StackedWidget m_pages {this};
};

/** \} */
} // namespace qotik

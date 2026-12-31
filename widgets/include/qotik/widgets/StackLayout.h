/**
 * \file
 * \brief One visible page at a time.
 */
#pragma once

#include <qotik/widgets/Layout.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Fits the selected page into the container. Measures all pages for stable sizing.
 * The layout controls visibility of all direct children except overlays.
 */
class StackLayout : public Layout
{
public:
    /** \brief Starts with the first page. \param margins Insets inside the stack. */
    explicit StackLayout(Margins margins = {})
        : Layout(margins)
    {
    }

    /** \brief Selects a page immediately. \param parent Container using this layout.
     * \param index Zero-based page. \return False for an invalid index.
     */
    bool setCurrentIndex(Widget& parent, int index)
    {
        if (index < 0)
        {
            return false;
        }

        int n = 0;
        for (auto* page : parent.children())
        {
            if (!page->isOverlay() && n++ == index)
            {
                m_index = index;
                apply(parent);
                return true;
            }
        }

        return false;
    }

    /** \brief Returns the selected index or the initial zero before the first layout. */
    int currentIndex() const noexcept
    {
        return m_index;
    }

protected:
    /** \brief Includes hidden pages when measuring and switching. */
    bool includesHidden() const noexcept override
    {
        return true;
    }

    /** \brief Returns the maximum preferred dimensions. \param items Pages. */
    Size measure(const std::vector<Widget*>& items) const override
    {
        Size size;
        for (auto* item : items)
        {
            const auto hint = item->preferredSize();
            size.setWidth((std::max)(hint.width(), size.width()));
            size.setHeight((std::max)(hint.height(), size.height()));
        }

        return size;
    }

    /** \brief Hides inactive pages. \param items Pages. \param area Inner rectangle. */
    void arrange(const std::vector<Widget*>& items, Rect area) const override
    {
        m_index = (std::min)(m_index, (std::max)(0, int(items.size()) - 1));
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            const bool show = int(i) == m_index;
            if (show)
            {
                place(*items[i], area);
            }

            items[i]->setVisible(show);
        }
    }

private:
    mutable int m_index = 0;
};

/** \} */
} // namespace qotik

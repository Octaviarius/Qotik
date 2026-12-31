/**
 * \file
 * \brief Switchable page container.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/StackLayout.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Owns pages in insertion order. Use addPage() and takePage() to change membership. */
class StackedWidget : public Widget
{
public:
    /** \brief Creates an empty stack. \param parent Optional owner. */
    explicit StackedWidget(Widget* parent = nullptr)
        : Widget(parent)
    {
        std::unique_ptr<StackLayout> layout(new StackLayout);
        m_stack = layout.get();
        m_pages.setLayout(std::move(layout));
        setLayout<BoxLayout>(Orientation::Vertical, 0);
    }

    /** \brief Returns the number of pages. */
    int count() const noexcept
    {
        return int(m_pages.children().size());
    }

    /** \brief Returns a borrowed page or null. \param index Zero-based position. */
    Widget* page(int index) const noexcept
    {
        return index >= 0 && index < count() ? m_pages.children()[index] : nullptr;
    }

    /** \brief Returns the selected index or -1 for an empty stack. */
    int currentIndex() const noexcept
    {
        return (std::min)(count() - 1, m_stack->currentIndex());
    }

    /** \brief Adopts a page. \param item Widget to reparent. \return Position or -1 for a duplicate or overlay. */
    int addPage(Widget& item)
    {
        if (item.isOverlay() || item.parent() == &m_pages)
        {
            return -1;
        }

        item.setParent(&m_pages);
        m_stack->apply(m_pages);
        if (count() == 1)
        {
            currentChanged(0);
        }

        return count() - 1;
    }

    /** \brief Detaches and hides a page. \param index Page to remove.
     * \return Ownership of the original widget, or null if out of range.
     */
    Widget* takePage(int index)
    {
        auto* item = page(index);
        if (!item)
        {
            return nullptr;
        }

        const int old = currentIndex();
        item->setVisible(false);
        item->setParent(nullptr);
        const int next = old > index ? old - 1 : (std::min)(old, count() - 1);
        if (next >= 0)
        {
            m_stack->setCurrentIndex(m_pages, next);
        }

        if (old >= index)
        {
            currentChanged(next);
        }

        return item;
    }

    /** \brief Changes the visible page. \param index Out-of-range positions are ignored. */
    void setCurrentIndex(int index)
    {
        if (index != currentIndex() && m_stack->setCurrentIndex(m_pages, index))
        {
            currentChanged(index);
        }
    }

    Signal<int> currentChanged; /**< New selection, or -1 after removing the last page. */
private:
    Widget       m_pages {this};
    StackLayout* m_stack;
};

/** \} */
} // namespace qotik

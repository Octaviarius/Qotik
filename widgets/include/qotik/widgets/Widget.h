/**
 * \file
 * \brief Lightweight nodes in a widget tree.
 */
#pragma once

#include <qotik/core/ClassMacros.h>
#include <qotik/widgets/Widgets.h>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/**
 * \brief A GUI-thread object owned by its parent.
 *
 * The parent deletes remaining children in reverse attachment order.
 * Stack children must be destroyed before the parent. Detach with setParent(nullptr)
 * to take ownership. Keep event receivers alive until dispatch returns and defer
 * structural changes during painting using the application loop.
 */
class QOTIK_WIDGETS_EXPORT Widget
{
public:
    /** \brief Creates a widget. \param parent Optional owner. \throws std::logic_error Outside the GUI thread. */
    explicit Widget(Widget* parent = nullptr);

    /** \brief Detaches and destroys the remaining subtree. */
    virtual ~Widget();

    /** \brief Returns the owner, or null for a root. */
    Widget* parent() const noexcept
    {
        return m_parent;
    }

    /** \brief Returns children in stacking order, valid until the tree changes. */
    const std::vector<Widget*>& children() const noexcept
    {
        return m_children;
    }

    /** \brief Transfers ownership. \param parent New owner or null.
     * \throws std::invalid_argument If the change would introduce a cycle.
     */
    void setParent(Widget* parent);

private:
    void detach() noexcept;

    Widget*              m_parent = nullptr;
    std::vector<Widget*> m_children;

    QOTIK_DISABLE_COPY_MOVE(Widget)
};

/** \} */
} // namespace qotik

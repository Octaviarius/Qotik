/**
 * \file
 * \brief Exclusive commands.
 */
#pragma once

#include <qotik/widgets/Action.h>
#include <qotik/widgets/Widgets.h>
#include <vector>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Retains a group of checkable actions with at most one checked member.
 * A repeated activation keeps the current choice. Do not edit membership
 * from a state notification. Destroying the group releases its bindings.
 */
class ActionGroup
{
public:
    /** \brief Creates an empty group. */
    ActionGroup() = default;

    /** \brief Releases members for reuse by another group. */
    ~ActionGroup()
    {
        for (auto& member : m_actions)
        {
            member.action->m_grouped = false;
        }
    }

    /** \brief Adds a shared action and enables toggle mode.
     * \param action Command to retain. \return False for null or grouped actions.
     */
    bool add(const std::shared_ptr<Action>& action)
    {
        if (!action || action->m_grouped)
        {
            return false;
        }

        auto* current = action.get();
        action->setCheckable(true);
        m_actions.push_back({action, action->changed.connect([this, current] { sync(current); })});
        action->m_grouped = true;
        sync(current);
        return true;
    }

    /** \brief Returns the checked member, or null if none is checked. */
    Action* checkedAction() const noexcept
    {
        return m_checked;
    }

private:
    QOTIK_DISABLE_COPY_MOVE(ActionGroup)
    struct Member
    {
        std::shared_ptr<Action> action;
        ScopedConnection        subscription;
    };

    void sync(Action* current)
    {
        if (!current->isChecked())
        {
            if (m_checked == current)
            {
                m_checked = nullptr;
            }

            return;
        }

        auto* previous = m_checked;
        m_checked      = current;
        if (previous && previous != current)
        {
            previous->setChecked(false);
        }
    }

    std::vector<Member> m_actions;
    Action*             m_checked = nullptr;
};

/** \} */
} // namespace qotik

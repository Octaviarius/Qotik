/**
 * \file
 * \brief Scope exit actions.
 */

#ifndef QOTIK_CORE_SCOPE_GUARD_H
#define QOTIK_CORE_SCOPE_GUARD_H

#include <functional>
#include <qotik/core/ClassMacros.h>
#include <utility>

namespace qotik
{
/** \addtogroup values */
/** \{ */

/**
 * \brief Runs a cleanup action on normal return and during stack unwinding.
 *
 * Give the guard a name and declare it after the resources it references.
 * Moving it transfers the action. Cleanup must never throw.
 */
class ScopeGuard
{
public:
    /**
     * \brief Arms the guard with a copyable callback.
     * \param action Cleanup to run once. An empty function creates an inert guard.
     */
    explicit ScopeGuard(std::function<void()> action)
        : m_action(std::move(action))
    {
    }

    /**
     * \brief Transfers responsibility for cleanup.
     * \param other Guard that becomes inert after the transfer.
     */
    ScopeGuard(ScopeGuard&& other) noexcept
    {
        m_action.swap(other.m_action);
    }

    /** \brief Runs the action unless ownership was transferred or dismissed. */
    ~ScopeGuard() noexcept
    {
        if (m_action)
        {
            m_action();
        }
    }

    /** \brief Discards the action without invoking it. Repeated calls are safe. */
    void dismiss() noexcept
    {
        m_action = nullptr;
    }

private:
    QOTIK_DISABLE_COPY(ScopeGuard)

    std::function<void()> m_action;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_SCOPE_GUARD_H

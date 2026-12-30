/**
 * \file
 * \brief Temporary value changes.
 */

#ifndef QOTIK_CORE_SCOPED_VALUE_ROLLBACK_H
#define QOTIK_CORE_SCOPED_VALUE_ROLLBACK_H

#include <qotik/core/ClassMacros.h>
#include <utility>

namespace qotik
{
/** \addtogroup values */
/** \{ */

/**
 * \brief Restores a saved value when a scope ends, including early exits.
 * \tparam T Copyable value type with nonthrowing restoration by assignment.
 *
 * Use a named guard to set a reentrancy flag temporarily. Nested guards
 * restore their own snapshots in reverse order of construction.
 */
template <typename T>
class ScopedValueRollback
{
public:
    /**
     * \brief Saves the current value without modifying it.
     * \param value Variable that must outlive the guard.
     */
    explicit ScopedValueRollback(T& value)
        : m_value(value)
        , m_saved(value)
    {
    }

    /**
     * \brief Saves the original value and assigns a temporary one.
     * \param value Variable that must outlive the guard.
     * \param temporary Replacement to use until scope exit.
     */
    ScopedValueRollback(T& value, T temporary)
        : ScopedValueRollback(value)
    {
        m_value = std::move(temporary);
    }

    /** \brief Restores the latest committed snapshot or the original value. */
    ~ScopedValueRollback() noexcept
    {
        m_value = std::move(m_saved);
    }

    /** \brief Saves the current value as the new restoration point for subsequent changes. */
    void commit()
    {
        m_saved = m_value;
    }

private:
    QOTIK_DISABLE_COPY_MOVE(ScopedValueRollback)

    T& m_value;
    T  m_saved;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_SCOPED_VALUE_ROLLBACK_H

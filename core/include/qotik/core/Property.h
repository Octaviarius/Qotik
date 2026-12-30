/**
 * \file
 * \brief Observable values with change notifications.
 */

#ifndef QOTIK_CORE_PROPERTY_H
#define QOTIK_CORE_PROPERTY_H

#include <qotik/core/Signal.h>
#include <utility>

namespace qotik
{
/** \addtogroup connections */
/** \{ */

/**
 * \brief Stores a value and emits changed only when the value changes.
 * \tparam T Copyable, assignable value type supporting equality comparison.
 *
 * Use a single thread or provide synchronization for concurrent access.
 *
 * A direct observer can read the updated value during notification.
 * A queued observer receives a copy of the value at the time of the
 * change, even if the property changes again before delivery. Use the
 * signal argument to process each transition in order on one loop.
 *
 * \code{.cpp}
 * qotik::Property<int> progress(0);
 * int notifications = 0;
 * progress.changed.connect([&](int) { ++notifications; });
 *
 * progress = 25;
 * progress = 25;
 * progress = 100;
 *
 * assert(progress.value() == 100);
 * assert(notifications == 2);
 * \endcode
 */
template <typename T>
class Property
{
public:
    /** \brief Value-initializes the stored value without emitting changed. */
    Property() = default;

    /**
     * \brief Initializes the property without emitting changed.
     * \param value Initial value.
     */
    explicit Property(T value)
        : m_value(std::move(value))
    {
    }

    /**
     * \brief Returns a reference to the stored value. Copy it to keep a snapshot.
     *
     * The reference aliases the property's storage. Later updates are
     * visible through it. Its lifetime ends with the property.
     */
    const T& value() const
    {
        return m_value;
    }

    /**
     * \brief Compares the new value with the current one and stores it before notifying subscribers.
     * \param value Proposed value.
     * \return True if the value changed. Equal values leave the property untouched.
     *
     * A direct slot can call setValue() again before the outer call
     * returns. Guard against feedback loops when observers update each
     * other. A slot exception propagates without rolling back the update.
     */
    bool setValue(T value)
    {
        if (m_value == value)
        {
            return false;
        }

        m_value = std::move(value);
        changed(m_value);

        return true;
    }

    /**
     * \brief Updates the property through setValue().
     * \param value Proposed value.
     * \return This property.
     */
    Property& operator=(T value)
    {
        setValue(std::move(value));

        return *this;
    }

    /** \brief Emits a copy of the new value after each successful update. */
    Signal<T> changed;

private:
    T m_value {};
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_PROPERTY_H

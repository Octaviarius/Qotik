/**
 * \file
 * \brief Weak references to shared Qotik objects.
 */

#ifndef QOTIK_CORE_POINTER_H
#define QOTIK_CORE_POINTER_H

#include <memory>
#include <qotik/core/Object.h>
#include <type_traits>

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Tracks a shared Object without extending its lifetime.
 * \tparam T Object or a derived receiver type.
 *
 * Lock the pointer once and retain the result while accessing the object.
 * Another thread may release the last owner immediately after isNull().
 * Locking protects lifetime only. Use queued operations for thread affinity.
 * \code{.cpp}
 * qotik::Pointer<qotik::Object> pointer = receiver;
 * if (auto owner = pointer.lock())
 * {
 *     owner->postEvent(std::make_shared<qotik::Event>(42));
 * }
 * \endcode
 */
template <typename T>
class Pointer
{
    static_assert(std::is_base_of<Object, T>::value, "Pointer requires a Qotik object");

public:
    /** \brief Creates an empty pointer. */
    Pointer() = default;

    /**
     * \brief Records a weak reference to the current ownership group.
     * \param object Shared receiver, or an empty pointer for an empty reference.
     */
    Pointer(const std::shared_ptr<T>& object)
        : m_object(object)
    {
    }

    /** \brief Returns true for an empty reference or a receiver with no remaining owners. */
    bool isNull() const noexcept
    {
        return m_object.expired();
    }

    /**
     * \brief Acquires a strong reference if the receiver is still alive.
     * \return A shared owner or an empty pointer when the receiver has expired.
     */
    std::shared_ptr<T> lock() const noexcept
    {
        return m_object.lock();
    }

    /** \brief Forgets the receiver without affecting other owners or observers. */
    void clear() noexcept
    {
        m_object.reset();
    }

private:
    std::weak_ptr<T> m_object;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_POINTER_H

/**
 * \file
 * \brief Base type for application-defined events.
 */

#ifndef QOTIK_CORE_EVENT_H
#define QOTIK_CORE_EVENT_H

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Carries a type identifier to Object::event().
 *
 * Derive a class from Event to add a payload. Assign distinct type identifiers
 * to the event kinds your receiver handles.
 *
 * The identifier has no reserved range or registry. The receiver decides
 * how to interpret it. A matching integer alone cannot validate a cast
 * to a derived event type. Keep the mapping between types and payloads
 * consistent across producers and receivers.
 *
 * \see Object::postEvent(), Object::event()
 */
class Event
{
public:
    /**
     * \brief Creates an event.
     * \param type Application-defined identifier returned by type().
     */
    explicit Event(int type)
        : m_type(type)
    {
    }

    /** \brief Destroys the event and any payload owned by a derived class. */
    virtual ~Event() = default;

    /** \brief Returns the identifier supplied at construction. */
    int type() const
    {
        return m_type;
    }

private:
    int m_type;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_EVENT_H

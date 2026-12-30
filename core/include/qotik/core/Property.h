#ifndef QOTIK_CORE_PROPERTY_H
#define QOTIK_CORE_PROPERTY_H

#include <qotik/core/Signal.h>
#include <utility>
namespace qotik
{
template <typename T>
class Property
{
public:
    Property() = default;
    explicit Property(T value)
        : m_value(std::move(value))
    {
    }
    const T& value() const
    {
        return m_value;
    }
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
    Property& operator=(T value)
    {
        setValue(std::move(value));
        return *this;
    }
    Signal<T> changed;

private:
    T m_value {};
};
} // namespace qotik

#endif // QOTIK_CORE_PROPERTY_H

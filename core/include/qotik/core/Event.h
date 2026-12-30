#ifndef QOTIK_CORE_EVENT_H
#define QOTIK_CORE_EVENT_H

namespace qotik
{
class Event
{
public:
    explicit Event(int type)
        : m_type(type)
    {
    }
    virtual ~Event() = default;
    int type() const
    {
        return m_type;
    }

private:
    int m_type;
};
} // namespace qotik

#endif // QOTIK_CORE_EVENT_H

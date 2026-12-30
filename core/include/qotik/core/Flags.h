#ifndef QOTIK_CORE_FLAGS_H
#define QOTIK_CORE_FLAGS_H

#include <type_traits>

namespace qotik
{
template <typename Enum>
class Flags
{
    static_assert(std::is_enum<Enum>::value, "Flags requires an enum type");

public:
    using Value = typename std::underlying_type<Enum>::type;

    constexpr Flags()
        : m_bits(0)
    {
    }
    constexpr Flags(Enum flag)
        : m_bits(static_cast<Value>(flag))
    {
    }

    constexpr Value value() const
    {
        return m_bits;
    }
    constexpr explicit operator bool() const
    {
        return m_bits != 0;
    }
    constexpr bool testFlag(Enum flag) const
    {
        return static_cast<Value>(flag) == 0 ? !m_bits :
                                               (m_bits & static_cast<Value>(flag)) == static_cast<Value>(flag);
    }
    Flags& setFlag(Enum flag, bool on = true)
    {
        return on ? (*this |= flag) : (*this &= ~Flags(flag));
    }
    constexpr bool operator==(Flags other) const
    {
        return m_bits == other.m_bits;
    }
    constexpr bool operator!=(Flags other) const
    {
        return !(*this == other);
    }
    constexpr Flags operator|(Flags other) const
    {
        return Flags(static_cast<Value>(m_bits | other.m_bits));
    }
    constexpr Flags operator&(Flags other) const
    {
        return Flags(static_cast<Value>(m_bits & other.m_bits));
    }
    constexpr Flags operator^(Flags other) const
    {
        return Flags(static_cast<Value>(m_bits ^ other.m_bits));
    }
    constexpr Flags operator~() const
    {
        return Flags(static_cast<Value>(~m_bits));
    }
    Flags& operator|=(Flags other)
    {
        return *this = *this | other;
    }
    Flags& operator&=(Flags other)
    {
        return *this = *this & other;
    }
    Flags& operator^=(Flags other)
    {
        return *this = *this ^ other;
    }

private:
    explicit constexpr Flags(Value bits)
        : m_bits(bits)
    {
    }
    Value m_bits;
};
} // namespace qotik

#endif // QOTIK_CORE_FLAGS_H

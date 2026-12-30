/**
 * \file
 * \brief Type-safe combinations of enum flags.
 */

#ifndef QOTIK_CORE_FLAGS_H
#define QOTIK_CORE_FLAGS_H

#include <type_traits>

namespace qotik
{
/** \addtogroup values */
/** \{ */

/**
 * \brief Combines bit masks from a single enumeration.
 * \tparam Enum Enum type whose nonzero flags represent individual bits or combinations.
 *
 * Choose disjoint powers of two for independent flags. A named
 * combination can then test several permissions at once. The empty
 * set has all bits clear, even if the enum has no named zero value.
 *
 * Construct the first operand from an enum value before combining flags.
 * \code{.cpp}
 * enum class Access
 * {
 *     None = 0,
 *     Read = 1,
 *     Write = 2,
 *     Both = 3
 * };
 *
 * auto permissions = qotik::Flags<Access>(Access::Read) | Access::Write;
 * assert(permissions.testFlag(Access::Both));
 *
 * permissions.setFlag(Access::Write, false);
 * assert(permissions.testFlag(Access::Read));
 * assert(!permissions.testFlag(Access::Both));
 * \endcode
 */
template <typename Enum>
class Flags
{
    static_assert(std::is_enum<Enum>::value, "Flags requires an enum type");

public:
    /** \brief Underlying integer type of the enumeration. */
    using Value = typename std::underlying_type<Enum>::type;

    /** \brief Creates an empty set. */
    constexpr Flags()
        : m_bits(0)
    {
    }

    /**
     * \brief Creates a set containing the bits of the supplied flag.
     * \param flag A single flag or a combination defined by the enum.
     */
    constexpr Flags(Enum flag)
        : m_bits(static_cast<Value>(flag))
    {
    }

    /** \brief Returns the bit mask in its underlying integer type. */
    constexpr Value value() const
    {
        return m_bits;
    }

    /** \brief Returns true when any bit is set. */
    constexpr explicit operator bool() const
    {
        return m_bits != 0;
    }

    /**
     * \brief Tests whether all requested bits are present.
     * \param flag Mask to test. A zero mask matches only an empty set.
     * \return True if the set matches the requested mask.
     *
     * For a nonzero mask, extra bits in the set have no effect. To test
     * whether any requested bit is present, use the result of the bitwise
     * AND operator in a condition. Equality compares the entire mask.
     */
    constexpr bool testFlag(Enum flag) const
    {
        return static_cast<Value>(flag) == 0 ? !m_bits :
                                               (m_bits & static_cast<Value>(flag)) == static_cast<Value>(flag);
    }

    /**
     * \brief Updates the bits selected by a mask.
     * \param flag Bits to update.
     * \param on True sets the selected bits and false clears them.
     * \return This set.
     */
    Flags& setFlag(Enum flag, bool on = true)
    {
        return on ? (*this |= flag) : (*this &= ~Flags(flag));
    }

    /**
     * \brief Returns true when the two masks are equal.
     * \param other Set to compare with this one.
     */
    constexpr bool operator==(Flags other) const
    {
        return m_bits == other.m_bits;
    }

    /**
     * \brief Returns true when the two masks differ.
     * \param other Set to compare with this one.
     */
    constexpr bool operator!=(Flags other) const
    {
        return !(*this == other);
    }

    /**
     * \brief Returns all bits present in either set.
     * \param other Set to combine with this one.
     */
    constexpr Flags operator|(Flags other) const
    {
        return Flags(static_cast<Value>(m_bits | other.m_bits));
    }

    /**
     * \brief Returns only bits present in both sets.
     * \param other Set to combine with this one.
     */
    constexpr Flags operator&(Flags other) const
    {
        return Flags(static_cast<Value>(m_bits & other.m_bits));
    }

    /**
     * \brief Returns bits present in exactly one set.
     * \param other Set to combine with this one.
     */
    constexpr Flags operator^(Flags other) const
    {
        return Flags(static_cast<Value>(m_bits ^ other.m_bits));
    }

    /** \brief Returns the complement across the full width of Value, including unnamed bits. */
    constexpr Flags operator~() const
    {
        return Flags(static_cast<Value>(~m_bits));
    }

    /**
     * \brief Adds the bits selected by the other mask.
     * \param other Mask to apply.
     * \return This set.
     */
    Flags& operator|=(Flags other)
    {
        return *this = *this | other;
    }

    /**
     * \brief Keeps only the bits selected by the other mask.
     * \param other Mask to apply.
     * \return This set.
     */
    Flags& operator&=(Flags other)
    {
        return *this = *this & other;
    }

    /**
     * \brief Toggles the bits selected by the other mask.
     * \param other Mask to apply.
     * \return This set.
     */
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

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_FLAGS_H

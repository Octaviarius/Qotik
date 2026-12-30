/**
 * \file
 * \brief Margins coordinates and arithmetic.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <type_traits>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Margins value. \tparam T Arithmetic coordinate type. */
template <typename T>
class BasicMargins
{
    static_assert(std::is_arithmetic<T>::value, "Coordinates must be arithmetic");

public:
    /** \brief Creates a zero value. */
    constexpr BasicMargins() noexcept
        : m_left()
        , m_top()
        , m_right()
        , m_bottom()
    {
    }

    /** \brief Creates a value. \param left Initial left.
     * \param top Initial top.
     * \param right Initial right.
     * \param bottom Initial bottom. */
    constexpr BasicMargins(T left, T top, T right, T bottom) noexcept
        : m_left(left)
        , m_top(top)
        , m_right(right)
        , m_bottom(bottom)
    {
    }

    /** \brief Truncates fractions for integral targets. \tparam U Source type. \param other Representable source value.
     */
    template <typename U>
    explicit constexpr BasicMargins(const BasicMargins<U>& other) noexcept
        : m_left(static_cast<T>(other.left()))
        , m_top(static_cast<T>(other.top()))
        , m_right(static_cast<T>(other.right()))
        , m_bottom(static_cast<T>(other.bottom()))
    {
    }

    /** \brief Returns the left component. */
    constexpr T left() const noexcept
    {
        return m_left;
    }

    /** \brief Sets the left component. \param value New component. */
    void setLeft(T value) noexcept
    {
        m_left = value;
    }

    /** \brief Returns the top component. */
    constexpr T top() const noexcept
    {
        return m_top;
    }

    /** \brief Sets the top component. \param value New component. */
    void setTop(T value) noexcept
    {
        m_top = value;
    }

    /** \brief Returns the right component. */
    constexpr T right() const noexcept
    {
        return m_right;
    }

    /** \brief Sets the right component. \param value New component. */
    void setRight(T value) noexcept
    {
        m_right = value;
    }

    /** \brief Returns the bottom component. */
    constexpr T bottom() const noexcept
    {
        return m_bottom;
    }

    /** \brief Sets the bottom component. \param value New component. */
    void setBottom(T value) noexcept
    {
        m_bottom = value;
    }

    /** \brief Returns whether the components are equal. \param other Value to compare. */
    constexpr bool operator==(const BasicMargins& other) const noexcept
    {
        return m_left == other.m_left && m_top == other.m_top && m_right == other.m_right && m_bottom == other.m_bottom;
    }

    /** \brief Returns whether the components are different. \param other Value to compare. */
    constexpr bool operator!=(const BasicMargins& other) const noexcept
    {
        return !(*this == other);
    }

    /** \brief Returns the component-wise sum. \tparam U Operand type. \param other Right operand. */
    template <typename U>
    constexpr BasicMargins<typename std::common_type<T, U>::type> operator+(const BasicMargins<U>& other) const noexcept
    {
        return {m_left + other.left(), m_top + other.top(), m_right + other.right(), m_bottom + other.bottom()};
    }

    /** \brief Returns the component-wise difference. \tparam U Operand type. \param other Right operand. */
    template <typename U>
    constexpr BasicMargins<typename std::common_type<T, U>::type> operator-(const BasicMargins<U>& other) const noexcept
    {
        return {m_left - other.left(), m_top - other.top(), m_right - other.right(), m_bottom - other.bottom()};
    }

    /** \brief Returns scaled components. \tparam U Arithmetic scale type. \param factor Scale factor, nonzero for
     * division. */
    template <typename U>
    constexpr BasicMargins<typename std::common_type<T, U>::type> operator*(U factor) const noexcept
    {
        return {m_left * factor, m_top * factor, m_right * factor, m_bottom * factor};
    }

    /** \brief Returns scaled components. \tparam U Arithmetic scale type. \param factor Scale factor, nonzero for
     * division. */
    template <typename U>
    constexpr BasicMargins<typename std::common_type<T, U>::type> operator/(U factor) const noexcept
    {
        return {m_left / factor, m_top / factor, m_right / factor, m_bottom / factor};
    }

private:
    T m_left;
    T m_top;
    T m_right;
    T m_bottom;
};

/** \brief Margins with int components. */
using Margins = BasicMargins<int>;

/** \brief Margins with float components. */
using MarginsF = BasicMargins<float>;

/** \} */
} // namespace qotik

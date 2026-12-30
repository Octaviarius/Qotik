/**
 * \file
 * \brief Point coordinates and arithmetic.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <type_traits>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Point value. \tparam T Arithmetic coordinate type. */
template <typename T>
class BasicPoint
{
    static_assert(std::is_arithmetic<T>::value, "Coordinates must be arithmetic");

public:
    /** \brief Creates a zero value. */
    constexpr BasicPoint() noexcept
        : m_x()
        , m_y()
    {
    }

    /** \brief Creates a value. \param x Initial x.
     * \param y Initial y. */
    constexpr BasicPoint(T x, T y) noexcept
        : m_x(x)
        , m_y(y)
    {
    }

    /** \brief Truncates fractions for integral targets. \tparam U Source type. \param other Representable source value.
     */
    template <typename U>
    explicit constexpr BasicPoint(const BasicPoint<U>& other) noexcept
        : m_x(static_cast<T>(other.x()))
        , m_y(static_cast<T>(other.y()))
    {
    }

    /** \brief Returns the x component. */
    constexpr T x() const noexcept
    {
        return m_x;
    }

    /** \brief Sets the x component. \param value New component. */
    void setX(T value) noexcept
    {
        m_x = value;
    }

    /** \brief Returns the y component. */
    constexpr T y() const noexcept
    {
        return m_y;
    }

    /** \brief Sets the y component. \param value New component. */
    void setY(T value) noexcept
    {
        m_y = value;
    }

    /** \brief Returns whether the components are equal. \param other Value to compare. */
    constexpr bool operator==(const BasicPoint& other) const noexcept
    {
        return m_x == other.m_x && m_y == other.m_y;
    }

    /** \brief Returns whether the components are different. \param other Value to compare. */
    constexpr bool operator!=(const BasicPoint& other) const noexcept
    {
        return !(*this == other);
    }

    /** \brief Returns the component-wise sum. \tparam U Operand type. \param other Right operand. */
    template <typename U>
    constexpr BasicPoint<typename std::common_type<T, U>::type> operator+(const BasicPoint<U>& other) const noexcept
    {
        return {m_x + other.x(), m_y + other.y()};
    }

    /** \brief Returns the component-wise difference. \tparam U Operand type. \param other Right operand. */
    template <typename U>
    constexpr BasicPoint<typename std::common_type<T, U>::type> operator-(const BasicPoint<U>& other) const noexcept
    {
        return {m_x - other.x(), m_y - other.y()};
    }

    /** \brief Returns scaled components. \tparam U Arithmetic scale type. \param factor Scale factor, nonzero for
     * division. */
    template <typename U>
    constexpr BasicPoint<typename std::common_type<T, U>::type> operator*(U factor) const noexcept
    {
        return {m_x * factor, m_y * factor};
    }

    /** \brief Returns scaled components. \tparam U Arithmetic scale type. \param factor Scale factor, nonzero for
     * division. */
    template <typename U>
    constexpr BasicPoint<typename std::common_type<T, U>::type> operator/(U factor) const noexcept
    {
        return {m_x / factor, m_y / factor};
    }

private:
    T m_x;
    T m_y;
};

/** \brief Point with int components. */
using Point = BasicPoint<int>;

/** \brief Point with float components. */
using PointF = BasicPoint<float>;

/** \} */
} // namespace qotik

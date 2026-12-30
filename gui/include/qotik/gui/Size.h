/**
 * \file
 * \brief Size coordinates and arithmetic.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <type_traits>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Size value. \tparam T Arithmetic coordinate type. */
template <typename T>
class BasicSize
{
    static_assert(std::is_arithmetic<T>::value, "Coordinates must be arithmetic");

public:
    /** \brief Creates a zero value. */
    constexpr BasicSize() noexcept
        : m_width()
        , m_height()
    {
    }

    /** \brief Creates a value. \param width Initial width.
     * \param height Initial height. */
    constexpr BasicSize(T width, T height) noexcept
        : m_width(width)
        , m_height(height)
    {
    }

    /** \brief Truncates fractions for integral targets. \tparam U Source type. \param other Representable source value.
     */
    template <typename U>
    explicit constexpr BasicSize(const BasicSize<U>& other) noexcept
        : m_width(static_cast<T>(other.width()))
        , m_height(static_cast<T>(other.height()))
    {
    }

    /** \brief Returns the width component. */
    constexpr T width() const noexcept
    {
        return m_width;
    }

    /** \brief Sets the width component. \param value New component. */
    void setWidth(T value) noexcept
    {
        m_width = value;
    }

    /** \brief Returns the height component. */
    constexpr T height() const noexcept
    {
        return m_height;
    }

    /** \brief Sets the height component. \param value New component. */
    void setHeight(T value) noexcept
    {
        m_height = value;
    }

    /** \brief Returns whether the components are equal. \param other Value to compare. */
    constexpr bool operator==(const BasicSize& other) const noexcept
    {
        return m_width == other.m_width && m_height == other.m_height;
    }

    /** \brief Returns whether the components are different. \param other Value to compare. */
    constexpr bool operator!=(const BasicSize& other) const noexcept
    {
        return !(*this == other);
    }

    /** \brief Returns the component-wise sum. \tparam U Operand type. \param other Right operand. */
    template <typename U>
    constexpr BasicSize<typename std::common_type<T, U>::type> operator+(const BasicSize<U>& other) const noexcept
    {
        return {m_width + other.width(), m_height + other.height()};
    }

    /** \brief Returns the component-wise difference. \tparam U Operand type. \param other Right operand. */
    template <typename U>
    constexpr BasicSize<typename std::common_type<T, U>::type> operator-(const BasicSize<U>& other) const noexcept
    {
        return {m_width - other.width(), m_height - other.height()};
    }

    /** \brief Returns scaled components. \tparam U Arithmetic scale type. \param factor Scale factor, nonzero for
     * division. */
    template <typename U>
    constexpr BasicSize<typename std::common_type<T, U>::type> operator*(U factor) const noexcept
    {
        return {m_width * factor, m_height * factor};
    }

    /** \brief Returns scaled components. \tparam U Arithmetic scale type. \param factor Scale factor, nonzero for
     * division. */
    template <typename U>
    constexpr BasicSize<typename std::common_type<T, U>::type> operator/(U factor) const noexcept
    {
        return {m_width / factor, m_height / factor};
    }

    /** \brief Returns true for non-positive width or height. */
    constexpr bool isEmpty() const noexcept
    {
        return m_width <= 0 || m_height <= 0;
    }

private:
    T m_width;
    T m_height;
};

/** \brief Size with int components. */
using Size = BasicSize<int>;

/** \brief Size with float components. */
using SizeF = BasicSize<float>;

/** \} */
} // namespace qotik

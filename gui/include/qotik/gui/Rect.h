/**
 * \file
 * \brief Rect coordinates and arithmetic.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <qotik/gui/Margins.h>
#include <qotik/gui/Point.h>
#include <qotik/gui/Size.h>
#include <type_traits>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Rect value. \tparam T Arithmetic coordinate type. */
template <typename T>
class BasicRect
{
    static_assert(std::is_arithmetic<T>::value, "Coordinates must be arithmetic");

public:
    /** \brief Creates a zero value. */
    constexpr BasicRect() noexcept
        : m_x()
        , m_y()
        , m_width()
        , m_height()
    {
    }

    /** \brief Creates a value. \param x Initial x.
     * \param y Initial y.
     * \param width Initial width.
     * \param height Initial height. */
    constexpr BasicRect(T x, T y, T width, T height) noexcept
        : m_x(x)
        , m_y(y)
        , m_width(width)
        , m_height(height)
    {
    }

    /** \brief Truncates fractions for integral targets. \tparam U Source type. \param other Representable source value.
     */
    template <typename U>
    explicit constexpr BasicRect(const BasicRect<U>& other) noexcept
        : m_x(static_cast<T>(other.x()))
        , m_y(static_cast<T>(other.y()))
        , m_width(static_cast<T>(other.width()))
        , m_height(static_cast<T>(other.height()))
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
    constexpr bool operator==(const BasicRect& other) const noexcept
    {
        return m_x == other.m_x && m_y == other.m_y && m_width == other.m_width && m_height == other.m_height;
    }

    /** \brief Returns whether the components are different. \param other Value to compare. */
    constexpr bool operator!=(const BasicRect& other) const noexcept
    {
        return !(*this == other);
    }

    /** \brief Returns scaled components. \tparam U Arithmetic scale type. \param factor Scale factor, nonzero for
     * division. */
    template <typename U>
    constexpr BasicRect<typename std::common_type<T, U>::type> operator*(U factor) const noexcept
    {
        return {m_x * factor, m_y * factor, m_width * factor, m_height * factor};
    }

    /** \brief Returns scaled components. \tparam U Arithmetic scale type. \param factor Scale factor, nonzero for
     * division. */
    template <typename U>
    constexpr BasicRect<typename std::common_type<T, U>::type> operator/(U factor) const noexcept
    {
        return {m_x / factor, m_y / factor, m_width / factor, m_height / factor};
    }

    /** \brief Returns true for non-positive width or height. */
    constexpr bool isEmpty() const noexcept
    {
        return m_width <= 0 || m_height <= 0;
    }

    /** \brief Creates a rectangle. \param origin Top left corner. \param size Extent. */
    constexpr BasicRect(BasicPoint<T> origin, BasicSize<T> size) noexcept
        : BasicRect(origin.x(), origin.y(), size.width(), size.height())
    {
    }

    /** \brief Returns the left of the rectangle. */
    constexpr T left() const noexcept
    {
        return x();
    }

    /** \brief Returns the top of the rectangle. */
    constexpr T top() const noexcept
    {
        return y();
    }

    /** \brief Returns the exclusive right of the rectangle. */
    constexpr T right() const noexcept
    {
        return x() + width();
    }

    /** \brief Returns the exclusive bottom of the rectangle. */
    constexpr T bottom() const noexcept
    {
        return y() + height();
    }

    /** \brief Returns the topLeft of the rectangle. */
    constexpr BasicPoint<T> topLeft() const noexcept
    {
        return {x(), y()};
    }

    /** \brief Returns the size of the rectangle. */
    constexpr BasicSize<T> size() const noexcept
    {
        return {width(), height()};
    }

    /** \brief Returns the center of the rectangle. */
    constexpr BasicPoint<T> center() const noexcept
    {
        return {x() + width() / 2, y() + height() / 2};
    }

    /** \brief Tests half-open bounds. \param p Point to test. */
    constexpr bool contains(BasicPoint<T> p) const noexcept
    {
        return p.x() >= left() && p.x() < right() && p.y() >= top() && p.y() < bottom();
    }

    /** \brief Moves the rectangle. \param dx Horizontal offset. \param dy Vertical offset. */
    void translate(T dx, T dy) noexcept
    {
        m_x += dx;
        m_y += dy;
    }

    /** \brief Returns the rectangle with edge offsets applied. \param l Left offset. \param t Top offset. \param r
     * Right offset. \param b Bottom offset. */
    constexpr BasicRect adjusted(T l, T t, T r, T b) const noexcept
    {
        return {x() + l, y() + t, width() + r - l, height() + b - t};
    }

    /** \brief Returns the remaining interior. \param margins Insets on each edge. */
    constexpr BasicRect marginsRemoved(BasicMargins<T> margins) const noexcept
    {
        return adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
    }

    /** \brief Returns the overlap or an empty rectangle. \param other Second rectangle. */
    BasicRect intersected(BasicRect other) const noexcept
    {
        T l = left() > other.left() ? left() : other.left();
        T t = top() > other.top() ? top() : other.top();
        T r = right() < other.right() ? right() : other.right();
        T b = bottom() < other.bottom() ? bottom() : other.bottom();
        return r > l && b > t ? BasicRect(l, t, r - l, b - t) : BasicRect();
    }

    /** \brief Returns the bounding box of nonempty rectangles. \param other Second rectangle. */
    BasicRect united(BasicRect other) const noexcept
    {
        if (isEmpty())
        {
            return other;
        }

        if (other.isEmpty())
        {
            return *this;
        }

        T l = left() < other.left() ? left() : other.left();
        T t = top() < other.top() ? top() : other.top();
        T r = right() > other.right() ? right() : other.right();
        T b = bottom() > other.bottom() ? bottom() : other.bottom();
        return {l, t, r - l, b - t};
    }

private:
    T m_x;
    T m_y;
    T m_width;
    T m_height;
};

/** \brief Rect with int components. */
using Rect = BasicRect<int>;

/** \brief Rect with float components. */
using RectF = BasicRect<float>;

/** \} */
} // namespace qotik

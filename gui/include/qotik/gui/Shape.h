/**
 * \file
 * \brief Contours for surface painting and picking.
 */
#pragma once

#include <cstdint>
#include <qotik/gui/Gui.h>
#include <qotik/gui/PainterPath.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Circular corner radii in clockwise order. */
struct CornerRadius
{
    float topLeft;     /**< Upper left. */
    float topRight;    /**< Upper right. */
    float bottomRight; /**< Lower right. */
    float bottomLeft;  /**< Lower left. */
};

/** \brief Compact shape in logical pixels. Custom paths are borrowed. */
class Shape
{
public:
    /** \brief Geometry selected at construction. */
    enum class Type : std::uint8_t
    {
        Rectangle, /**< Possibly rounded rectangle. */
        Capsule,   /**< Maximum uniform radius. */
        Ellipse,   /**< Inscribed ellipse. */
        Slanted,   /**< Parallelogram. */
        Path       /**< Explicit local contour. */
    };

    /** \brief Returns a rectangle. \param radius Common corner radius. */
    static Shape rectangle(float radius = 0) noexcept
    {
        return rectangle({radius, radius, radius, radius});
    }

    /** \brief Returns a rectangle. \param corners Radii, reduced proportionally to fit. */
    static Shape rectangle(CornerRadius corners) noexcept
    {
        Shape s(Type::Rectangle);
        s.m_radius = corners;
        return s;
    }

    /** \brief Returns a capsule along the longer axis. */
    static Shape capsule() noexcept
    {
        return Shape(Type::Capsule);
    }

    /** \brief Returns an ellipse. */
    static Shape ellipse() noexcept
    {
        return Shape(Type::Ellipse);
    }

    /** \brief Returns a parallelogram with circular corners.
     * \param offset Horizontal displacement of the top relative to the bottom.
     * \param radius Corner radius, reduced to fit adjacent edges.
     */
    static Shape slanted(float offset, float radius = 0) noexcept
    {
        Shape s(Type::Slanted);
        s.m_slant = {offset, radius};
        return s;
    }

    /** \brief Returns a contour in painter coordinates, independent of nonempty layout bounds.
     * \param path Must outlive this shape and its copies.
     */
    static Shape path(const PainterPath& path) noexcept
    {
        Shape s(Type::Path);
        s.m_path = &path;
        return s;
    }

    /** \brief Prevents borrowing temporaries. */
    static Shape path(const PainterPath&&) = delete;

    /** \brief Returns the selected geometry. */
    Type type() const noexcept
    {
        return m_type;
    }

    /** \brief Returns fitted corner radii for rectangles and capsules, zero otherwise.
     * \param bounds Target rectangle.
     */
    QOTIK_GUI_EXPORT CornerRadius radii(RectF bounds) const noexcept;

    /** \brief Builds the drawing contour on the GUI thread. \param bounds Target rectangle. */
    QOTIK_GUI_EXPORT PainterPath outline(RectF bounds) const;

    /** \brief Tests the filled contour on the GUI thread.
     * \param bounds Target rectangle. \param point Position in the same coordinates.
     */
    QOTIK_GUI_EXPORT bool contains(RectF bounds, PointF point) const;

private:
    explicit Shape(Type type) noexcept
        : m_type(type)
        , m_radius {}
    {
    }

    struct Slant
    {
        float offset, radius;
    };

    Type m_type;
    union
    {
        CornerRadius       m_radius;
        Slant              m_slant;
        const PainterPath* m_path;
    };
};

/** \} */
} // namespace qotik

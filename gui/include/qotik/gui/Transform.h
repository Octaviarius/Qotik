/**
 * \file
 * \brief Affine coordinate mapping.
 */
#pragma once

#include <cmath>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Rect.h>
#include <stdexcept>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Two-dimensional affine map, initially the identity. */
struct Transform
{
    float a = 1; /**< Horizontal basis X. */
    float b = 0; /**< Horizontal basis Y. */
    float c = 0; /**< Vertical basis X. */
    float d = 1; /**< Vertical basis Y. */
    float x = 0; /**< Horizontal offset. */
    float y = 0; /**< Vertical offset. */

    /** \brief Maps a point. \param p Local coordinates. \return Destination coordinates. */
    PointF map(PointF p) const noexcept
    {
        return {a * p.x() + c * p.y() + x, b * p.x() + d * p.y() + y};
    }

    /** \brief Maps all corners. \param r Local rectangle. \return Axis-aligned bounding box. */
    RectF mapRect(RectF r) const noexcept
    {
        if (r.isEmpty())
        {
            return {};
        }

        const auto  center = map(r.center());
        const float w      = std::abs(a) * r.width() + std::abs(c) * r.height();
        const float h      = std::abs(b) * r.width() + std::abs(d) * r.height();
        return {center.x() - w / 2, center.y() - h / 2, w, h};
    }

    /** \brief Returns the inverse. \throws std::domain_error For singular maps. */
    Transform inverted() const
    {
        float det = a * d - b * c;
        if (det == 0)
        {
            throw std::domain_error("Singular transform");
        }

        Transform t;
        t.a = d / det;
        t.b = -b / det;
        t.c = -c / det;
        t.d = a / det;
        t.x = -(t.a * x + t.c * y);
        t.y = -(t.b * x + t.d * y);
        return t;
    }

    /** \brief Appends a local translation. \param dx Horizontal shift. \param dy Vertical shift. */
    void translate(float dx, float dy)
    {
        auto p = map({dx, dy});
        x      = p.x();
        y      = p.y();
    }

    /** \brief Appends local scaling. \param sx Horizontal factor. \param sy Vertical factor. */
    void scale(float sx, float sy)
    {
        a *= sx;
        b *= sx;
        c *= sy;
        d *= sy;
    }

    /** \brief Appends a shear. \param sx Horizontal slope. \param sy Vertical slope. */
    void shear(float sx, float sy)
    {
        combine(1, sy, sx, 1);
    }

    /** \brief Appends a clockwise rotation in screen coordinates. \param degrees Angle in degrees. */
    void rotate(float degrees)
    {
        float t = degrees * 0.017453292519943295f;
        combine(std::cos(t), std::sin(t), -std::sin(t), std::cos(t));
    }

private:
    void combine(float u, float v, float s, float t)
    {
        auto i = a * u + c * v, j = b * u + d * v;
        c = a * s + c * t;
        d = b * s + d * t;
        a = i;
        b = j;
    }
};

/** \} */
} // namespace qotik

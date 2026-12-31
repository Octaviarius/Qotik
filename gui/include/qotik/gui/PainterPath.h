/**
 * \file
 * \brief Curves, contours and point containment.
 */
#pragma once

#include <memory>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Rect.h>
namespace qotik
{
namespace detail
{
    struct PathGeometry;
} // namespace detail

/** \addtogroup gui */
/** \{ */

/**
 * \brief Editable vector contours with even-odd filling.
 *
 * Copies share data until edited. Draw and query on the GUI thread within
 * one application lifetime. Coordinates are local to the painter. The first
 * segment starts at (0, 0) unless moveTo() or arcTo() supplies a start.
 * Open contours close implicitly for filling only. Native geometry is cached
 * until the next edit. Allocation failures propagate to the caller.
 */
class PainterPath
{
public:
    /** \brief Starts an empty path. */
    QOTIK_GUI_EXPORT PainterPath();

    /** \brief Shares the source until either is edited. \param other Source path. */
    PainterPath(const PainterPath& other) noexcept = default;

    /** \brief Shares the source data. \param other Source path. \return This path. */
    PainterPath& operator=(const PainterPath& other) noexcept = default;

    /** \brief Returns true if there are no drawable segments. */
    QOTIK_GUI_EXPORT bool isEmpty() const noexcept;

    /** \brief Discards every contour and returns to (0, 0). */
    QOTIK_GUI_EXPORT void clear();

    /** \brief Starts a new contour. \param point Local starting point. */
    QOTIK_GUI_EXPORT void moveTo(PointF point);

    /** \brief Starts a new contour. \param x Horizontal position. \param y Vertical position. */
    void moveTo(float x, float y)
    {
        moveTo({x, y});
    }

    /** \brief Appends a straight segment. \param end Endpoint. */
    QOTIK_GUI_EXPORT void lineTo(PointF end);

    /** \brief Appends a straight segment. \param x Endpoint x. \param y Endpoint y. */
    void lineTo(float x, float y)
    {
        lineTo({x, y});
    }

    /** \brief Appends a quadratic Bezier curve. \param control Control point. \param end Endpoint. */
    QOTIK_GUI_EXPORT void quadTo(PointF control, PointF end);

    /** \brief Appends a cubic Bezier curve.
     * \param first First control. \param second Second control. \param end Endpoint.
     */
    QOTIK_GUI_EXPORT void cubicTo(PointF first, PointF second, PointF end);

    /**
     * \brief Appends an elliptical arc, joining an open contour with a line.
     * \param bounds Ellipse bounds. Empty bounds do nothing.
     * \param start Degrees from the rightmost point, positive counterclockwise.
     * \param sweep Signed degrees, limited to a single turn in either direction.
     * \throws std::invalid_argument For nonfinite angles.
     */
    QOTIK_GUI_EXPORT void arcTo(RectF bounds, float start, float sweep);

    /** \brief Joins the current contour to its start. Does nothing without an open contour. */
    QOTIK_GUI_EXPORT void closeSubpath();

    /** \brief Tests the even-odd fill area, independent of pen width.
     * \param point Local point. \return True for a point inside the fill.
     * \throws std::system_error On native geometry failure.
     */
    QOTIK_GUI_EXPORT bool contains(PointF point) const;

    /** \brief Returns local geometric bounds, empty for an empty path.
     * \throws std::system_error If native geometry creation fails.
     */
    QOTIK_GUI_EXPORT RectF bounds() const;

private:
    friend class Painter;
    friend struct detail::PathGeometry;
    struct Private;
    void                     detach();
    std::shared_ptr<Private> d;
};

/** \} */
} // namespace qotik

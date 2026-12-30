/**
 * \file
 * \brief Scoped drawing on a window.
 */
#pragma once

#include <qotik/core/ClassMacros.h>
#include <qotik/gui/Brush.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Pen.h>
#include <qotik/gui/Rect.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

class Window;
namespace detail
{
    struct Surface;
} // namespace detail

/**
 * \brief Draws in client pixels within a Window::paintEvent() callback.
 *
 * Create one local painter inside the callback and destroy it before returning.
 * The window owns the target. Each painter starts with a black pen, no fill,
 * zero translation and a clip limited to the damaged area. The default
 * antialiasing and alpha blending are supplied by the platform.
 */
class Painter
{
public:
    /** \brief Starts drawing. \param window Window currently repainting on the GUI thread.
     * \throws std::logic_error Outside painting or when a painter is active.
     * \throws std::system_error If native resources cannot be created.
     */
    QOTIK_GUI_EXPORT explicit Painter(Window& window);

    /** \brief Presents the drawing and discards any saved states. */
    QOTIK_GUI_EXPORT ~Painter() noexcept;

    /** \brief Clears the current clip. \param color Replacement color. */
    QOTIK_GUI_EXPORT void clear(Color color);

    /** \brief Saves the pen, brush, origin and clipping bounds. */
    QOTIK_GUI_EXPORT void save();

    /** \brief Pops the most recent saved state. \throws std::logic_error If the stack is empty. */
    QOTIK_GUI_EXPORT void restore();

    /** \brief Sets the stroke. \param pen New settings copied by value. */
    QOTIK_GUI_EXPORT void setPen(Pen pen);

    /** \brief Selects a one-pixel stroke. \param color New color. */
    void setPen(Color color)
    {
        setPen(Pen(color));
    }

    /** \brief Returns current stroke settings. */
    QOTIK_GUI_EXPORT Pen pen() const;

    /** \brief Sets the fill. \param brush New settings copied by value. */
    QOTIK_GUI_EXPORT void setBrush(Brush brush);

    /** \brief Selects a solid fill. \param color Fill color. */
    void setBrush(Color color)
    {
        setBrush(Brush(color));
    }

    /** \brief Returns current fill settings. */
    QOTIK_GUI_EXPORT Brush brush() const;

    /** \brief Moves the origin without moving existing clips.
     * \param x Horizontal offset. \param y Vertical offset.
     */
    QOTIK_GUI_EXPORT void translate(float x, float y);

    /** \brief Returns the accumulated offset in client coordinates. */
    QOTIK_GUI_EXPORT PointF origin() const;

    /** \brief Intersects the current clip with local bounds. \param area Local rectangle. */
    QOTIK_GUI_EXPORT void intersectClipRect(RectF area);

    /** \brief Returns current clipping bounds in local coordinates. */
    QOTIK_GUI_EXPORT RectF clipRect() const;

    /** \brief Clips to a rectangle with integral or custom coordinates.
     * \tparam T Coordinate type. \param area Local rectangle.
     */
    template <typename T>
    void intersectClipRect(BasicRect<T> area)
    {
        intersectClipRect(RectF(area));
    }

    /** \brief Fills a rectangle with integral or custom coordinates.
     * \tparam T Coordinate type. \param rect Local bounds. \param color Solid color.
     */
    template <typename T>
    void fillRect(BasicRect<T> rect, Color color)
    {
        fillRect(RectF(rect), color);
    }

    /** \brief Fills a local rectangle without changing state.
     * \param rect Local bounds. \param color Solid color.
     */
    QOTIK_GUI_EXPORT void fillRect(RectF rect, Color color);

private:
    QOTIK_DISABLE_COPY_MOVE(Painter)
    detail::Surface* d;
};

/** \} */
} // namespace qotik

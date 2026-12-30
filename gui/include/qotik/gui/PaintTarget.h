/**
 * \file
 * \brief Borrowed destinations for Painter.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <qotik/gui/Rect.h>

namespace qotik
{
class Window;
class Image;
namespace detail
{
    struct Surface;
} // namespace detail

/** \addtogroup gui */
/** \{ */

/**
 * \brief Adapts a drawable object for use with Painter.
 *
 * Pass this view by value on the GUI thread. Copies refer to the same
 * surface and see changes to its size. The owner must outlive all uses
 * of the view and any painter created from it.
 *
 * \code
 * void drawBackground(qotik::PaintTarget target)
 * {
 *     qotik::Painter painter(target);
 *     painter.fillRect(target.rect(), qotik::Color::White);
 * }
 * \endcode
 */
class PaintTarget
{
public:
    /** \brief Borrows a bitmap for offscreen drawing. \param image Owner that must outlive the painter. */
    QOTIK_GUI_EXPORT PaintTarget(Image& image) noexcept;

    /** \brief Borrows a window without allocating drawing resources.
     * \param window Window to draw on during its paintEvent() callback.
     */
    QOTIK_GUI_EXPORT PaintTarget(Window& window) noexcept;

    /** \brief Returns the current drawable size in pixels.
     * \throws std::system_error If the native size cannot be queried.
     */
    QOTIK_GUI_EXPORT Size size() const;

    /** \brief Returns the full bounds at (0, 0), independent of the painter's clip.
     * \throws std::system_error If the native size cannot be queried.
     */
    Rect rect() const
    {
        return {Point(), size()};
    }

private:
    friend class Painter;
    explicit PaintTarget(detail::Surface* surface) noexcept
        : d(surface)
    {
    }

    detail::Surface* d;
};

/** \} */
} // namespace qotik

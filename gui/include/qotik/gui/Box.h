/**
 * \file
 * \brief Layout-independent surface description.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <qotik/gui/Pen.h>
#include <qotik/gui/Shape.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Surface drawn by Painter::drawBox(). No widget state or layout data.
 * Keep borrowed custom paths alive while drawing or querying bounds.
 */
struct Box
{
    Shape shape      = Shape::rectangle(); /**< Outer silhouette. */
    Color background = Color::Transparent; /**< Base fill. */
    Pen   border {Color::Transparent, 0};  /**< Inward stroke. */
    float opacity = 1;                     /**< Combined opacity, clamped to [0,1]. */

    /** \brief Returns conservative paint bounds in logical coordinates.
     * \param rect Layout area. A custom contour supplies its own bounds.
     */
    QOTIK_GUI_EXPORT RectF visualBounds(RectF rect) const;
};

/** \} */
} // namespace qotik

/**
 * \file
 * \brief Shared appearance for a widget tree.
 */
#pragma once

#include <qotik/gui/Font.h>
#include <qotik/gui/PainterPath.h>
#include <qotik/widgets/Metrics.h>
#include <qotik/widgets/Palette.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Contours shared by a style's drawing and input routines. */
enum class Primitive
{
    Panel,     /**< Container background. */
    Button,    /**< Pressable surface. */
    Field,     /**< Input area. */
    Indicator, /**< Toggle box. */
    Track,     /**< Slider channel. */
    Handle,    /**< Draggable thumb. */
    Progress   /**< Filled range. */
};

/** \brief Shared GUI-thread settings. Configure before installation.
 * The application owns installed styles. Reinstall after an in-place change.
 */
class QOTIK_WIDGETS_EXPORT Style
{
public:
    /** \brief Releases style resources. Detach the style before destruction. */
    virtual ~Style() = default;

    /** \brief Builds the local contour used for painting and picking.
     * Override this for custom silhouettes. Return an empty path for empty bounds.
     * \param element Primitive to shape. \param bounds Local pixel rectangle.
     */
    virtual PainterPath outline(Primitive element, Rect bounds) const;

    /** \brief Tests the center of a pixel against the same contour used for drawing.
     * \param element Shape role. \param bounds Local bounds. \param point Local position.
     */
    bool contains(Primitive element, Rect bounds, Point point) const;

    Metrics metrics; /**< Geometry shared by controls and primitives. */

    Palette palette; /**< Colors used by primitives. */
    Font    font;    /**< Default text font. */
};

/** \} */
} // namespace qotik

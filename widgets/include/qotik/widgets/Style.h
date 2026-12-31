/**
 * \file
 * \brief Shared appearance for a widget tree.
 */
#pragma once
#include <qotik/gui/Font.h>
#include <qotik/gui/PainterPath.h>
#include <qotik/gui/Shape.h>
#include <qotik/widgets/Metrics.h>
#include <qotik/widgets/Palette.h>
#include <qotik/widgets/State.h>
#include <qotik/widgets/StyleOption.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

class Painter;

/** \brief Shared GUI-thread settings. Configure before installation.
 * The application owns installed styles. Reinstall after an in-place change.
 * Draw methods borrow a local painter on the GUI thread. Preserve its state
 * when overriding a primitive. Geometry and text errors propagate from Gui.
 */
class Style
{
public:
    /** \brief Starts with the default palette, dimensions and system font. */
    QOTIK_WIDGETS_EXPORT Style();

    /** \brief Copies visual settings. \param other Source settings. */
    QOTIK_WIDGETS_EXPORT Style(const Style& other);

    /** \brief Assigns visual settings. \param other Source settings. \return This style. */
    QOTIK_WIDGETS_EXPORT Style& operator=(const Style& other);

    /** \brief Releases style resources. Detach the style before destruction. */
    QOTIK_WIDGETS_EXPORT virtual ~Style();

    /** \brief Paints one reusable part, preserving painter state.
     * \param painter Local painter. \param element Primitive ID. \param option Borrowed parameters.
     */
    virtual void drawPrimitive(Painter& painter, Primitive element, const StyleOption& option) const = 0;

    /** \brief Paints a complete element. Unknown elements may be ignored.
     * \param painter Local painter. \param control Element ID. \param option Borrowed parameters.
     */
    virtual void drawControl(Painter& painter, Control control, const StyleOption& option) const = 0;

    /** \brief Returns a logical dimension. \param id Dimension ID. */
    QOTIK_WIDGETS_EXPORT virtual float metric(Metric id) const;

    /** \brief Returns the default colors used in the absence of an override. */
    virtual const Palette& defaultPalette() const noexcept
    {
        return palette;
    }

    /** \brief Resolves borrowed colors. \param option Local style parameters. */
    const Palette& colors(const StyleOption& option) const noexcept
    {
        return option.palette ? *option.palette : defaultPalette();
    }

    /** \brief Returns conservative paint bounds in local pixels, including any external effects.
     * Override when a style draws outside the layout rectangle. Round fractional edges outwards.
     * \param control Element ID. \param option Local parameters.
     */
    virtual Rect visualBounds(Control control, const StyleOption& option) const
    {
        (void)control;
        return option.rect;
    }

    /** \brief Returns local part bounds, empty for an absent part.
     * \param control Element ID. \param part Region ID. \param option Local parameters.
     */
    QOTIK_WIDGETS_EXPORT virtual Rect partRect(Control control, PartId part, const StyleOption& option) const;

    /** \brief Returns a region ID or zero outside the element.
     * \param control Element ID. \param point Local pixel. \param option Local parameters.
     */
    QOTIK_WIDGETS_EXPORT virtual PartId hitTest(Control control, Point point, const StyleOption& option) const;

    /** \brief Computes preferred dimensions including decoration.
     * \param control Element ID. \param contents Unadorned size. \param option Local parameters.
     */
    QOTIK_WIDGETS_EXPORT virtual Size sizeFromContents(Control control, Size contents, const StyleOption& option) const;

    /** \brief Returns the local shape used for painting and picking.
     * Override this for custom silhouettes. Keep borrowed paths alive through the draw or hit test.
     * \param element Primitive to shape. \param bounds Local pixel rectangle.
     */
    QOTIK_WIDGETS_EXPORT virtual Shape shape(Primitive element, Rect bounds) const;

    /** \brief Returns the equivalent path. \param element Primitive ID. \param bounds Target area. */
    QOTIK_WIDGETS_EXPORT PainterPath outline(Primitive element, Rect bounds) const;

    /** \brief Tests the center of a pixel against the same contour used for drawing.
     * \param element Shape role. \param bounds Local bounds. \param point Local position.
     */
    QOTIK_WIDGETS_EXPORT bool contains(Primitive element, Rect bounds, Point point) const;

    /** \brief Returns caption dimensions including artwork and any gap. \param option Local label parameters. */
    QOTIK_WIDGETS_EXPORT Size labelSize(const TextOption& option) const;

    /** \brief Returns the rounded-up extent of a single line in the style font.
     * \param text UTF-8 content. \throws std::invalid_argument For invalid UTF-8.
     */
    QOTIK_WIDGETS_EXPORT Size textSize(const std::string& text) const;

    Metrics metrics; /**< Geometry shared by controls and primitives. */

    Palette palette; /**< Colors used by primitives. */
    Font    font;    /**< Default text font. */
};

/** \} */
} // namespace qotik

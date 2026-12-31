/**
 * \file
 * \brief Scoped drawing on a paint target.
 */
#pragma once
#include <memory>
#include <qotik/core/ClassMacros.h>
#include <qotik/gui/Brush.h>
#include <qotik/gui/Font.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Icon.h>
#include <qotik/gui/PaintTarget.h>
#include <qotik/gui/Pen.h>
#include <qotik/gui/Rect.h>
#include <qotik/gui/Transform.h>
#include <vector>

namespace qotik
{
/** \addtogroup gui */
/** \{ */

namespace detail
{
    struct RasterTiles;
} // namespace detail

class PainterPath;
class TextLayout;
struct Box;
struct ImageBrush;
struct Gradient;
class Image;

/**
 * \brief Draws on a borrowed PaintTarget in pixel coordinates.
 *
 * Use one painter at a time per surface on the GUI thread. For a Window,
 * create the painter inside Window::paintEvent() and destroy it before returning.
 * Each painter starts with a black pen, no fill, zero translation and a clip
 * limited to the damaged area. The platform supplies antialiasing and blending.
 */
class Painter
{
public:
    /** \brief Starts drawing. \param target Borrowed destination. Its owner must outlive the painter.
     * \throws std::logic_error Outside painting or when a painter is active.
     * \throws std::system_error If native resources cannot be created.
     */
    QOTIK_GUI_EXPORT explicit Painter(PaintTarget target);

    /** \brief Presents the drawing and discards any saved states. */
    QOTIK_GUI_EXPORT ~Painter() noexcept;

    /** \brief Returns a borrowed view of the current destination. */
    PaintTarget target() const noexcept
    {
        return PaintTarget(d);
    }

    /** \brief Scales the complete bitmap into a local rectangle using linear interpolation.
     * \param destination Local extent. \param image Source borrowed during this call.
     * \throws std::system_error If the target cannot upload the image. */
    QOTIK_GUI_EXPORT void drawImage(RectF destination, const Image& image);

    /** \brief Draws a surface without modifying painter settings.
     * \param rect Local bounds. \param box Surface description borrowed during the call.
     * \throws std::system_error On native geometry or layer failure.
     */
    QOTIK_GUI_EXPORT void drawBox(RectF rect, const Box& box);

    /** \brief Draws a surface in converted coordinates.
     * \tparam T Coordinate type. \param rect Local bounds. \param box Surface description.
     */
    template <typename T>
    void drawBox(BasicRect<T> rect, const Box& box)
    {
        drawBox(RectF(rect), box);
    }

    /** \brief Maps a bitmap onto a closed contour using its local bounds.
     * \param path Target silhouette. \param brush Mapping and borrowed bitmap.
     * \throws std::invalid_argument For invalid slice margins.
     * \throws std::logic_error For an image with an active painter.
     */
    QOTIK_GUI_EXPORT void fillPath(const PainterPath& path, const ImageBrush& brush);

    /** \brief Draws an aspect-preserving icon centered in a local area using the current transform and DPI.
     * \param rect Available space. \param icon Borrowed image variants. \param mode Requested state.
     */
    QOTIK_GUI_EXPORT void drawIcon(RectF rect, const Icon& icon, IconMode mode = IconMode::Normal);

    /** \brief Clears the current clip. \param color Replacement color. */
    QOTIK_GUI_EXPORT void clear(Color color);

    /** \brief Saves the font, pen, brush, origin and clipping bounds. */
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

    /** \brief Returns the current local-to-target transformation. */
    QOTIK_GUI_EXPORT Transform transform() const;
    /** \brief Replaces the transformation without moving existing clips.
     * \param value Invertible mapping. \throws std::domain_error For singular maps. */
    QOTIK_GUI_EXPORT void setTransform(Transform value);
    /** \brief Rotates subsequent drawing. \param degrees Clockwise angle. */
    void rotate(float degrees)
    {
        auto t = transform();
        t.rotate(degrees);
        setTransform(t);
    }

    /** \brief Scales subsequent drawing. \param x Horizontal factor. \param y Vertical factor. */
    void scale(float x, float y)
    {
        auto t = transform();
        t.scale(x, y);
        setTransform(t);
    }

    /** \brief Shears subsequent drawing. \param x Horizontal slope. \param y Vertical slope. */
    void shear(float x, float y)
    {
        auto t = transform();
        t.shear(x, y);
        setTransform(t);
    }

    /** \brief Moves the origin without moving existing clips.
     * \param x Horizontal offset. \param y Vertical offset.
     */
    QOTIK_GUI_EXPORT void translate(float x, float y);

    /** \brief Returns the accumulated offset in client coordinates. */
    QOTIK_GUI_EXPORT PointF origin() const;

    /** \brief Intersects the clip with the mapped axis-aligned bounding box. \param area Local rectangle. */
    QOTIK_GUI_EXPORT void intersectClipRect(RectF area);

    /** \brief Intersects the current clip with a filled path until restore().
     * The mask stays fixed in target space. An empty path clips everything.
     * \param path Local path. \throws std::system_error On native layer failure.
     */
    QOTIK_GUI_EXPORT void clipPath(const PainterPath& path);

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

    /** \brief Strokes a line using the current pen.
     * \param from Local start. \param to Local end.
     */
    QOTIK_GUI_EXPORT void drawLine(PointF from, PointF to);

    /** \brief Strokes a line with arbitrary coordinate precision.
     * \tparam T Coordinate type. \param from Local start. \param to Local end.
     */
    template <typename T>
    void drawLine(BasicPoint<T> from, BasicPoint<T> to)
    {
        drawLine(PointF(from), PointF(to));
    }

    /** \brief Fills and strokes a closed polygon using the even-odd rule.
     * \param points Ordered local vertices. Fewer than three are ignored.
     * \throws std::system_error On native geometry failure.
     */
    QOTIK_GUI_EXPORT void drawPolygon(const std::vector<PointF>& points);

    /** \brief Fills and strokes a rectangle. Empty bounds are ignored.
     * \param rect Local bounds.
     */
    QOTIK_GUI_EXPORT void drawRect(RectF rect);

    /** \brief Draws a rectangle with arbitrary coordinate precision.
     * \tparam T Coordinate type. \param rect Local bounds.
     */
    template <typename T>
    void drawRect(BasicRect<T> rect)
    {
        drawRect(RectF(rect));
    }

    /** \brief Fills and strokes a rounded rectangle. Empty bounds are ignored.
     * \param rect Local bounds. \param radius Corner radius clamped to half the shorter side.
     */
    QOTIK_GUI_EXPORT void drawRoundedRect(RectF rect, float radius);

    /** \brief Draws a rounded rectangle with arbitrary coordinate precision.
     * \tparam T Coordinate type. \param rect Local bounds. \param radius Corner radius clamped to half the shorter
     * side.
     */
    template <typename T>
    void drawRoundedRect(BasicRect<T> rect, float radius)
    {
        drawRoundedRect(RectF(rect), radius);
    }

    /** \brief Fills and strokes a ellipse. Empty bounds are ignored.
     * \param rect Local bounds.
     */
    QOTIK_GUI_EXPORT void drawEllipse(RectF rect);

    /** \brief Draws a ellipse with arbitrary coordinate precision.
     * \tparam T Coordinate type. \param rect Local bounds.
     */
    template <typename T>
    void drawEllipse(BasicRect<T> rect)
    {
        drawEllipse(RectF(rect));
    }

    /** \brief Fills and outlines a path with current settings.
     * \param path Local contours. \throws std::system_error On native geometry failure.
     */
    QOTIK_GUI_EXPORT void drawPath(const PainterPath& path);

    /** \brief Fills a path without changing state.
     * \param path Local contours. \param brush Fill to use.
     * \throws std::system_error On native geometry failure.
     */
    QOTIK_GUI_EXPORT void fillPath(const PainterPath& path, Brush brush);

    /** \brief Fills a closed shape without changing the brush.
     * \param path Local contours. \param gradient Local linear or radial fill.
     * \throws std::invalid_argument For invalid stops, radius or coincident linear endpoints.
     * \throws std::system_error On native resource failure. */
    QOTIK_GUI_EXPORT void fillPath(const PainterPath& path, const Gradient& gradient);

    /** \brief Strokes a path without changing state.
     * \param path Local contours. \param pen Stroke to use.
     * \throws std::system_error On native geometry failure.
     */
    QOTIK_GUI_EXPORT void strokePath(const PainterPath& path, Pen pen);

    /** \brief Draws the border of a closed path entirely inside its filled area.
     * The stroke follows the original contour, including holes. Neither the clip
     * nor the selected pen changes. Empty paths and disabled pens do nothing.
     * \param path Closed local contours. \param pen Color and inward thickness in pixels.
     * \throws std::system_error If native drawing resources cannot be created.
     */
    QOTIK_GUI_EXPORT void strokePathInside(const PainterPath& path, Pen pen);

    /** \brief Selects the text style. \param font Settings to copy. */
    QOTIK_GUI_EXPORT void setFont(const Font& font);

    /** \brief Returns the selected text style. */
    QOTIK_GUI_EXPORT Font font() const;

    /** \brief Draws vertically centered, unwrapped text using the pen color.
     * \param rect Local layout and clip bounds. \param alignment Horizontal alignment.
     * \param text UTF-8 text. \throws std::invalid_argument For invalid UTF-8.
     * \throws std::system_error If native layout fails.
     */
    QOTIK_GUI_EXPORT void drawText(RectF rect, Alignment alignment, const std::string& text);

    /** \brief Draws left-aligned text. \param rect Local bounds. \param text UTF-8 text. */
    void drawText(RectF rect, const std::string& text)
    {
        drawText(rect, Alignment::Left, text);
    }

    /** \brief Draws text with custom coordinate precision.
     * \tparam T Coordinate type. \param rect Local bounds.
     * \param alignment Horizontal alignment. \param text UTF-8 text.
     */
    template <typename T>
    void drawText(BasicRect<T> rect, Alignment alignment, const std::string& text)
    {
        drawText(RectF(rect), alignment, text);
    }

    /** \brief Draws left-aligned text with custom coordinate precision.
     * \tparam T Coordinate type. \param rect Local bounds. \param text UTF-8 text.
     */
    template <typename T>
    void drawText(BasicRect<T> rect, const std::string& text)
    {
        drawText(RectF(rect), text);
    }

    /** \brief Draws shaped text with the current pen and clip.
     * \param origin Top left corner. \param layout Borrowed paragraph with its own font. */
    QOTIK_GUI_EXPORT void drawTextLayout(PointF origin, const TextLayout& layout);

private:
    QOTIK_DISABLE_COPY_MOVE(Painter)
    friend struct detail::RasterTiles;
    struct RasterTile;
    QOTIK_GUI_EXPORT std::shared_ptr<RasterTile> captureTile();
    QOTIK_GUI_EXPORT void                        drawTile(RectF destination, const RasterTile& tile);
    QOTIK_GUI_EXPORT std::shared_ptr<detail::RasterTiles>* rasterTiles(Rect area, Color& background) const;

    detail::Surface* d;
};

/** \} */
} // namespace qotik

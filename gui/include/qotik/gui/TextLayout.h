/**
 * \file
 * \brief Shaped multiline text.
 */
#pragma once

#include <memory>
#include <qotik/gui/Font.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Rect.h>
#include <vector>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Immutable layout shared by drawing, hit testing and selection on the GUI thread.
 * Positions are UTF-8 byte offsets at code point boundaries. Invalid offsets throw std::out_of_range. */
class TextLayout
{
public:
    /** \brief Shapes a paragraph, preserving explicit line breaks.
     * \param text UTF-8 contents copied during construction.
     * \param font Font to shape with. \param width Wrap width in pixels or zero to disable wrapping.
     * \throws std::invalid_argument For invalid UTF-8 or width. */
    QOTIK_GUI_EXPORT TextLayout(const std::string& text, const Font& font, float width = 0);
    /** \brief Returns logical bounds including trailing spaces. */
    QOTIK_GUI_EXPORT SizeF size() const;
    /** \brief Returns the insertion bar. \param offset Byte position including the end. */
    QOTIK_GUI_EXPORT RectF caret(std::size_t offset) const;
    /** \brief Finds the nearest insertion position. \param point Layout coordinates. */
    QOTIK_GUI_EXPORT std::size_t hitTest(PointF point) const;
    /** \brief Returns highlight rectangles for either selection direction.
     * \param anchor Fixed offset. \param cursor Moving offset. */
    QOTIK_GUI_EXPORT std::vector<RectF> selection(std::size_t anchor, std::size_t cursor) const;

private:
    friend class Painter;
    struct Data;
    std::shared_ptr<const Data> d;
};

/** \} */
} // namespace qotik

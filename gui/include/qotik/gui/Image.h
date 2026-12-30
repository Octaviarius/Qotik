/**
 * \file
 * \brief Decoded images.
 */
#pragma once

#include <memory>
#include <qotik/gui/Color.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Rect.h>
#include <string>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Owns a premultiplied bitmap on the GUI thread. Destroy before Application.
 * Native codec or allocation errors throw std::system_error. Coordinates use physical pixels.
 */
class Image
{
public:
    /** \brief Creates a transparent drawable bitmap. \param extent Positive pixel dimensions.
     * \throws std::invalid_argument For empty dimensions. */
    QOTIK_GUI_EXPORT explicit Image(Size extent);

    /** \brief Decodes the first frame and releases the file. \param path UTF-8 file name. */
    QOTIK_GUI_EXPORT explicit Image(const std::string& path);
    /** \brief Releases bitmap resources. */
    QOTIK_GUI_EXPORT ~Image();
    /** \brief Returns pixel dimensions. */
    QOTIK_GUI_EXPORT Size size() const noexcept;
    /** \brief Reads one straight-alpha pixel after painting. \throws std::logic_error While a painter is active. \param
     * point Pixel location.
     * \throws std::out_of_range Outside the bitmap. */
    QOTIK_GUI_EXPORT Color pixel(Point point) const;

private:
    friend class Painter;
    friend class PaintTarget;
    struct Private;
    std::unique_ptr<Private> d;
};

/** \} */
} // namespace qotik

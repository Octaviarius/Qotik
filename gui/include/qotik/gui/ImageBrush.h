/**
 * \file
 * \brief Image placement inside a painter path.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <qotik/gui/Margins.h>
#include <qotik/gui/Point.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

class Image;
/** \brief Mapping from source pixels to local coordinates. */
enum class ImageFit
{
    Original, /**< One source pixel per local unit, cropped if needed. */
    Stretch,  /**< Resize independently along both axes. */
    Contain,  /**< Fit the complete image without changing its aspect ratio. */
    Cover,    /**< Preserve aspect and crop to fill. */
    Tile,     /**< Repeat from the upper left. */
    NineSlice /**< Stretch the center and edges while preserving corners. */
};

/** \brief Borrowed image fill. The image must outlive painting. */
struct ImageBrush
{
    /** \brief Constructs a brush. \param source Inactive image. \param mode Placement. */
    explicit ImageBrush(const Image& source, ImageFit mode = ImageFit::Stretch)
        : image(source)
        , fit(mode)
    {
    }

    /** \brief Prevents borrowing temporaries. */
    ImageBrush(const Image&&, ImageFit = ImageFit::Stretch) = delete;
    const Image& image;          /**< Source bitmap. */
    ImageFit     fit;            /**< Mapping mode. */
    PointF  anchor {0.5f, 0.5f}; /**< Horizontal and vertical alignment from 0 to 1 for Original, Cover and Contain. */
    Margins slices;              /**< Nonnegative source pixel margins leaving a nonempty center. */
};

/** \} */
} // namespace qotik

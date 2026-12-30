/**
 * \file
 * \brief Style dimensions in client pixels.
 */
#pragma once

#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Shared dimensions. Use nonnegative sizes and positive stroke widths. */
struct Metrics
{
    int   spacing       = 8;  /**< Gap between adjacent parts. */
    int   padding       = 8;  /**< Inset around text and symbols. */
    int   indicatorSize = 20; /**< Side of a toggle indicator. */
    int   minimumHeight = 36; /**< Minimum push button height. */
    float radius        = 6;  /**< Corner radius, clamped to half the short edge. */
    float borderWidth   = 1;  /**< Inward outline width. */
    float focusWidth    = 2;  /**< Inward keyboard focus ring width. */
};

/** \} */
} // namespace qotik

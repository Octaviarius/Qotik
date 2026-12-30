/**
 * \file
 * \brief Linear and radial fills.
 */
#pragma once

#include <qotik/gui/Color.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Point.h>
#include <vector>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief A position and color along a gradient. */
struct GradientStop
{
    float position; /**< Fraction in [0,1], in nondecreasing order. */
    Color color;    /**< Straight-alpha stop color. */
};

/** \brief Multistop fill in local coordinates. Endpoint colors extend beyond the gradient. */
struct Gradient
{
    PointF                    start;  /**< Linear start or radial center. */
    PointF                    end;    /**< Linear end. Ignored for radial fills. */
    float                     radius; /**< Positive for circular fills, zero for linear fills. */
    std::vector<GradientStop> stops;  /**< At least two ordered color stops. */
};

/** \} */
} // namespace qotik

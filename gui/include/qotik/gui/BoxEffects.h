/**
 * \file
 * \brief Optional decorations for painted surfaces.
 */
#pragma once
#include <qotik/gui/Gradient.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Pen.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief A uniform tint or borrowed gradient in local painter coordinates. */
struct BackgroundLayer
{
    /** \brief Adds a solid layer. \param color Fill color with alpha. */
    BackgroundLayer(Color color)
        : color(color)
    {
    }

    /** \brief Adds a gradient. \param fill Keep alive while using this layer. */
    BackgroundLayer(const Gradient& fill)
        : gradient(&fill)
    {
    }

    /** \brief Prevents borrowing temporaries. */
    BackgroundLayer(const Gradient&&) = delete;
    Color           color             = Color::Transparent; /**< Uniform color when no gradient is set. */
    const Gradient* gradient          = nullptr;            /**< Optional linear or radial fill. */
};

/** \brief Independent inward pens. When supplied these replace the uniform border. */
struct Borders
{
    Pen left {Color::Transparent, 0};   /**< Left side. */
    Pen top {Color::Transparent, 0};    /**< Top side. */
    Pen right {Color::Transparent, 0};  /**< Right side. */
    Pen bottom {Color::Transparent, 0}; /**< Bottom side. */
};

/** \brief Decoration outside the silhouette, independent of input and layout. */
struct Outline
{
    Pen   pen {Color::Transparent, 0}; /**< Ring thickness and color. */
    float offset = 0;                  /**< Gap in logical pixels. Negative values move the ring inward. */
};

/** \brief Optional effects stored by the caller and shared between boxes.
 * Draw the base fill first, followed by backgrounds in insertion order, then the border.
 */
struct BoxEffects
{
    const Borders* borders = nullptr; /**< Optional borrowed side pens replacing the uniform border. */
    Outline        outline;           /**< Additional focus or decorative ring. */

    std::vector<BackgroundLayer> backgrounds; /**< Bottom to top. */
};

/** \} */
} // namespace qotik

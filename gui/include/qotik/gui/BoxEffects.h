/**
 * \file
 * \brief Optional decorations for painted surfaces.
 */
#pragma once

#include <qotik/gui/Gradient.h>
#include <qotik/gui/Gui.h>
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

/** \brief Optional effects stored by the caller and shared between boxes.
 * Draw the base fill first, followed by backgrounds in insertion order, then the border.
 */
struct BoxEffects
{
    std::vector<BackgroundLayer> backgrounds; /**< Bottom to top. */
};

/** \} */
} // namespace qotik

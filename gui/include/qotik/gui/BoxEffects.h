/**
 * \file
 * \brief Optional decorations for painted surfaces.
 */
#pragma once
#include <qotik/gui/Gradient.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/ImageBrush.h>
#include <qotik/gui/Pen.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief A tint, borrowed image or gradient in local painter coordinates. */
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
    /** \brief Adds a borrowed image. \param fill Keep brush and image alive until drawing completes. */
    BackgroundLayer(const ImageBrush& fill)
        : image(&fill)
    {
    }

    /** \brief Prevents borrowing temporary brushes. */
    BackgroundLayer(const ImageBrush&&) = delete;
    const ImageBrush* image             = nullptr; /**< Optional image fill. */

    Color           color    = Color::Transparent; /**< Uniform color when no gradient is set. */
    const Gradient* gradient = nullptr;            /**< Optional linear or radial fill. */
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

/** \brief Relief with a light source above and to the left. */
struct Bevel
{
    /** \brief Orientation of the outer and inner slopes. */
    enum Type
    {
        Raised, /**< Light upper edge. */
        Sunken, /**< Dark upper edge. */
        Ridge,  /**< Raised outside and recessed inside. */
        Groove  /**< Recessed outside and raised inside. */
    };

    Type  type  = Raised;             /**< Relief profile. */
    float width = 0;                  /**< Total inward thickness. Zero disables relief. */
    Color light {255, 255, 255, 190}; /**< Highlight. */
    Color dark {0, 0, 0, 105};        /**< Shaded edge. */
};

/** \brief A colored silhouette with finite blur support. */
struct Shadow
{
    Color  color {0, 0, 0, 90}; /**< Shadow tint and strength. */
    PointF offset;              /**< Displacement in local pixels. */
    float  blur   = 0;          /**< Blur extent on each side. Nonpositive selects a vector shadow. */
    float  spread = 0;          /**< Positive expands an outer shadow or shrinks an inset opening. */
    bool   inset  = false;      /**< Draw inside the contour above background layers. */
};

/** \brief Optional effects stored by the caller and shared between boxes.
 * Draw the base fill first, followed by backgrounds in insertion order, then the border.
 */
struct BoxEffects
{
    Bevel bevel; /**< Relief above fills and below the border. */

    const Borders* borders = nullptr; /**< Optional borrowed side pens replacing the uniform border. */
    Outline        outline;           /**< Additional focus or decorative ring. */

    float backdropBlur = 0; /**< Positive local blur scale for the underlying target. Skipped inside path-mask layers.
                             */

    std::vector<Shadow> shadows; /**< Outer shadows below the fill, then inset shadows above it. */

    std::vector<BackgroundLayer> backgrounds; /**< Bottom to top. */
};

/** \} */
} // namespace qotik

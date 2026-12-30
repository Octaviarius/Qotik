/**
 * \file
 * \brief Shared appearance for a widget tree.
 */
#pragma once

#include <qotik/gui/Font.h>
#include <qotik/widgets/Metrics.h>
#include <qotik/widgets/Palette.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Shared GUI-thread settings. Configure before installation.
 * The application owns installed styles. Reinstall after an in-place change.
 */
class QOTIK_WIDGETS_EXPORT Style
{
public:
    /** \brief Releases style resources. Detach the style before destruction. */
    virtual ~Style() = default;

    Metrics metrics; /**< Geometry shared by controls and primitives. */

    Palette palette; /**< Colors used by primitives. */
    Font    font;    /**< Default text font. */
};

/** \} */
} // namespace qotik

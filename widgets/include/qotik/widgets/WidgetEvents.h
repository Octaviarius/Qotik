/**
 * \file
 * \brief Picking and local input data.
 */
#pragma once

#include <cstdint>
#include <qotik/gui/WindowEvents.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

class Widget;

/** \brief Identifies a widget-specific region. Zero always means a miss. */
using PartId = std::uint16_t;

/** \brief One picking result borrowed from the current tree. */
struct HitResult
{
    Widget* widget; /**< Topmost input target or null. */
    PartId  part;   /**< Region selected by that widget or zero. */
};

/** \} */

/** \brief Mouse input translated into widget coordinates during dispatch. */
struct WidgetMouseEvent
{
    Point       position;   /**< Local position. */
    MouseButton button;     /**< Changed button, or None for motion and scrolling. */
    int         wheelDelta; /**< Signed wheel units. */
    PartId      part;       /**< Hit region, or zero outside a captured widget. */
};
} // namespace qotik

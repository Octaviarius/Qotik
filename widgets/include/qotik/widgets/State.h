/**
 * \file
 * \brief Shared state flags for input and painting.
 */
#pragma once

#include <qotik/core/Flags.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Independent flags passed to style primitives. */
enum class State : unsigned
{
    Visible          = 1,    /**< Participates in painting and picking. */
    Enabled          = 2,    /**< Accepts input. */
    Hovered          = 4,    /**< Under the pointer. */
    Pressed          = 8,    /**< Armed for release. */
    Focused          = 16,   /**< Receives keyboard input. */
    Checked          = 32,   /**< Toggle is on. */
    Selected         = 64,   /**< Selected in a collection. */
    Bordered         = 128,  /**< Draw a frame border. */
    ReadOnly         = 256,  /**< Editing is disabled. */
    Default          = 512,  /**< Default action. */
    HasMenu          = 1024, /**< The entire button opens an attached menu. */
    PartiallyChecked = 2048  /**< A check box shows a mixed selection. Checked is also set. */
};

/** \brief Combination of state flags. */
using States = Flags<State>;

/** \} */
} // namespace qotik

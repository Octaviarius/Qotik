/**
 * \file
 * \brief Theme colors for style primitives.
 */
#pragma once

#include <qotik/gui/Color.h>
#include <qotik/widgets/State.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Colors for one role. Disabled wins over pressed, then hovered. */
struct StateColors
{
    Color normal;   /**< Resting color. */
    Color hovered;  /**< Under the pointer. */
    Color pressed;  /**< During activation. */
    Color disabled; /**< Input is disabled. */

    /** \brief Resolves this role. \param states Effective flags of the part being drawn. */
    Color color(States states) const noexcept
    {
        if (!states.testFlag(State::Enabled))
        {
            return disabled;
        }

        if (states.testFlag(State::Pressed))
        {
            return pressed;
        }

        return states.testFlag(State::Hovered) ? hovered : normal;
    }
};

/** \brief Copyable visual roles. Configure before installing the style. */
struct Palette
{
    Color window        = Color::fromRgb(0xf4f6fb); /**< Window background. */
    Color panel         = Color::White;             /**< Container surface. */
    Color field         = Color::White;             /**< Text input surface. */
    Color text          = Color::fromRgb(0x192442); /**< Foreground on panels. */
    Color muted         = Color::fromRgb(0x758199); /**< Disabled text. */
    Color onAccent      = Color::White;             /**< Text and checks on accent fills. */
    Color border        = Color::fromRgb(0xb7c2d6); /**< Outlines and separators. */
    Color track         = Color::fromRgb(0xdce3ef); /**< Unfilled range. */
    Color focus         = Color::fromRgb(0xe38b23); /**< Keyboard focus ring. */
    Color selection     = Color::fromRgb(0x3654d8); /**< Selected item background. */
    Color onSelection   = Color::White;             /**< Selected item text. */
    Color textSelection = Color::fromRgb(0xdce3ef); /**< Selection under editable text. */
    Color caret         = Color::fromRgb(0x192442); /**< Insertion cursor. */

    StateColors accent = {Color::fromRgb(0x3654d8),
                          Color::fromRgb(0x4868ef),
                          Color::fromRgb(0x233d9d),
                          Color::fromRgb(0x929db6)}; /**< Primary actions. */
};

/** \} */
} // namespace qotik

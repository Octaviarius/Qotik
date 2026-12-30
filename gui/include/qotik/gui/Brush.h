/**
 * \file
 * \brief Solid fill settings.
 */
#pragma once

#include <qotik/gui/Color.h>
#include <qotik/gui/Gui.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief A solid fill with straight alpha. */
class Brush
{
public:
    /** \brief Creates a fill. \param color Fill color, transparent by default. */
    constexpr Brush(Color color = Color::Transparent) noexcept
        : m_color(color)
    {
    }

    /** \brief Returns the fill color. */
    constexpr Color color() const noexcept
    {
        return m_color;
    }

    /** \brief Changes the fill. \param color New fill color. */
    void setColor(Color color) noexcept
    {
        m_color = color;
    }

    /** \brief Returns true for a visible fill. */
    constexpr bool isEnabled() const noexcept
    {
        return m_color.alpha() != 0;
    }

private:
    Color m_color;
};

/** \} */
} // namespace qotik

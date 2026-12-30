/**
 * \file
 * \brief Solid stroke settings.
 */
#pragma once

#include <qotik/gui/Color.h>
#include <qotik/gui/Gui.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief A centered solid stroke in client pixels. */
class Pen
{
public:
    /** \brief Creates a stroke. \param color Stroke color. \param width Non-positive widths suppress the stroke. */
    constexpr Pen(Color color = Color::Black, float width = 1) noexcept
        : m_color(color)
        , m_width(width)
    {
    }

    /** \brief Returns the stroke color. */
    constexpr Color color() const noexcept
    {
        return m_color;
    }

    /** \brief Returns the stroke width in pixels. */
    constexpr float width() const noexcept
    {
        return m_width;
    }

    /** \brief Returns true for a visible stroke. */
    constexpr bool isEnabled() const noexcept
    {
        return m_width > 0 && m_color.alpha() != 0;
    }

    /** \brief Changes the stroke color. \param color New color. */
    void setColor(Color color) noexcept
    {
        m_color = color;
    }

    /** \brief Changes the width. \param width Non-positive widths disable the stroke. */
    void setWidth(float width) noexcept
    {
        m_width = width;
    }

private:
    Color m_color;
    float m_width;
};

/** \} */
} // namespace qotik

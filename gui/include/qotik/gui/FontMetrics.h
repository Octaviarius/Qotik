/**
 * \file
 * \brief Measurements for system text.
 */
#pragma once

#include <qotik/gui/Font.h>
#include <qotik/gui/Gui.h>
#include <qotik/gui/Rect.h>

namespace qotik
{
/** \addtogroup gui */
/** \{ */

/**
 * \brief Measures unwrapped UTF-8 with the same layout engine as Painter.
 *
 * Use on the GUI thread. Invalid UTF-8 throws std::invalid_argument and
 * native failures throw std::system_error. Measurements use client pixels.
 */
class FontMetrics
{
public:
    /** \brief Measures a font's baseline and line spacing.
     * \param font Settings copied for subsequent measurements.
     */
    QOTIK_GUI_EXPORT explicit FontMetrics(const Font& font);

    /** \brief Returns the distance from the line top to the baseline. */
    float ascent() const noexcept
    {
        return m_ascent;
    }

    /** \brief Returns the distance from the baseline to the line bottom. */
    float descent() const noexcept
    {
        return m_height - m_ascent;
    }

    /** \brief Returns the native line height. */
    float height() const noexcept
    {
        return m_height;
    }

    /** \brief Returns the advance including trailing whitespace. \param text UTF-8 string. */
    QOTIK_GUI_EXPORT float horizontalAdvance(const std::string& text) const;

    /** \brief Returns layout bounds excluding trailing whitespace. \param text UTF-8 string. */
    QOTIK_GUI_EXPORT RectF boundingRect(const std::string& text) const;

private:
    Font  m_font;
    float m_ascent;
    float m_height;
};

/** \} */
} // namespace qotik

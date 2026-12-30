/**
 * \file
 * \brief System font selection.
 */
#pragma once

#include <cmath>
#include <qotik/gui/Gui.h>
#include <stdexcept>
#include <string>

namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Copyable font request. The native text engine resolves missing families and glyphs. */
class Font
{
public:
    /** \brief Requests the system message font at its normal size. */
    Font() = default;

    /** \brief Requests a family at a given size.
     * \param family UTF-8 family or empty for the system default.
     * \param pixelSize Positive em size in client pixels.
     * \throws std::invalid_argument For nonpositive or nonfinite sizes.
     */
    Font(const std::string& family, float pixelSize)
        : m_family(family)
    {
        setPixelSize(pixelSize);
    }

    /** \brief Returns the requested UTF-8 family or an empty string for the system default. */
    const std::string& family() const noexcept
    {
        return m_family;
    }

    /** \brief Changes the requested family. \param family UTF-8 name or empty for the default. */
    void setFamily(const std::string& family)
    {
        m_family = family;
    }

    /** \brief Returns the requested em size, or zero for the system size. */
    float pixelSize() const noexcept
    {
        return m_size;
    }

    /** \brief Sets the em size. \param size Client pixels.
     * \throws std::invalid_argument For nonpositive or nonfinite sizes.
     */
    void setPixelSize(float size)
    {
        if (!(size > 0) || !std::isfinite(size))
        {
            throw std::invalid_argument("Invalid font size");
        }

        m_size = size;
    }

    /** \brief Returns whether bold weight was requested. */
    bool isBold() const noexcept
    {
        return m_bold;
    }

    /** \brief Changes the requested weight. \param bold True for bold. */
    void setBold(bool bold) noexcept
    {
        m_bold = bold;
    }

    /** \brief Returns whether italic style was requested. */
    bool isItalic() const noexcept
    {
        return m_italic;
    }

    /** \brief Changes the requested style. \param italic True for italic. */
    void setItalic(bool italic) noexcept
    {
        m_italic = italic;
    }

    /** \brief Compares all requested properties. \param other Second font. \return True for equal settings. */
    bool operator==(const Font& other) const noexcept
    {
        return m_family == other.m_family && m_size == other.m_size && m_bold == other.m_bold
            && m_italic == other.m_italic;
    }

private:
    std::string m_family;
    float       m_size   = 0;
    bool        m_bold   = false;
    bool        m_italic = false;
};

/** \brief Horizontal alignment within a vertically centered text box. */
enum class Alignment
{
    Left,   /**< Align to the left edge. */
    Center, /**< Center horizontally. */
    Right   /**< Align to the right edge. */
};

/** \} */
} // namespace qotik

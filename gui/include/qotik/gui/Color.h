/**
 * \file
 * \brief Device-independent byte colors.
 */
#pragma once

#include <cstdint>
#include <qotik/gui/Gui.h>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Stores unpremultiplied sRGB color and opacity in four bytes. */
class Color
{
public:
    /** \brief Common colors encoded as RRGGBBAA. */
    enum Named : std::uint32_t
    {
        Transparent = 0,           /**< Fully transparent black. */
        Black       = 0x000000ffu, /**< Opaque black. */
        White       = 0xffffffffu, /**< Opaque white. */
        Red         = 0xff0000ffu, /**< Opaque red. */
        Green       = 0x00ff00ffu, /**< Opaque green. */
        Blue        = 0x0000ffffu  /**< Opaque blue. */
    };

    /** \brief Constructs a named color. \param value Color, defaulting to black. */
    constexpr Color(Named value = Black) noexcept
        : m_value(value)
    {
    }

    /** \brief Constructs a color from byte components.
     * \param red Red intensity. \param green Green intensity.
     * \param blue Blue intensity. \param alpha Opacity from 0 to 255.
     */
    constexpr Color(std::uint8_t red, std::uint8_t green, std::uint8_t blue, std::uint8_t alpha = 255) noexcept
        : m_value((std::uint32_t(red) << 24) | (std::uint32_t(green) << 16) | (std::uint32_t(blue) << 8) | alpha)
    {
    }

    /** \brief Returns an opaque color. \param value RGB packed as 0xRRGGBB. */
    static constexpr Color fromRgb(std::uint32_t value) noexcept
    {
        return fromRgba((value << 8) | 255u);
    }

    /** \brief Returns a color. \param value RGBA packed as 0xRRGGBBAA. */
    static constexpr Color fromRgba(std::uint32_t value) noexcept
    {
        return Color(static_cast<Named>(value));
    }

    /** \brief Returns packed 0xRRGGBB without opacity. */
    constexpr std::uint32_t rgb() const noexcept
    {
        return m_value >> 8;
    }

    /** \brief Returns packed 0xRRGGBBAA. */
    constexpr std::uint32_t rgba() const noexcept
    {
        return m_value;
    }

    /** \brief Returns red intensity. */
    constexpr std::uint8_t red() const noexcept
    {
        return static_cast<std::uint8_t>(m_value >> 24);
    }

    /** \brief Returns green intensity. */
    constexpr std::uint8_t green() const noexcept
    {
        return static_cast<std::uint8_t>(m_value >> 16);
    }

    /** \brief Returns blue intensity. */
    constexpr std::uint8_t blue() const noexcept
    {
        return static_cast<std::uint8_t>(m_value >> 8);
    }

    /** \brief Returns opacity, where 255 means opaque. */
    constexpr std::uint8_t alpha() const noexcept
    {
        return static_cast<std::uint8_t>(m_value);
    }

    /** \brief Returns true for identical components. \param other Comparison color. */
    constexpr bool operator==(Color other) const noexcept
    {
        return rgba() == other.rgba();
    }

    /** \brief Returns true for different components. \param other Comparison color. */
    constexpr bool operator!=(Color other) const noexcept
    {
        return !(*this == other);
    }

private:
    std::uint32_t m_value;
};

/** \} */
} // namespace qotik

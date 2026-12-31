/**
 * \file
 * \brief Resolution and state variants of an icon.
 */
#pragma once

#include <qotik/gui/Gui.h>
#include <qotik/gui/Image.h>
#include <vector>
namespace qotik
{
/** \addtogroup gui */
/** \{ */

/** \brief Display variant independent of widget classes. */
enum class IconMode
{
    Normal,  /**< Default artwork. */
    Hovered, /**< Highlight. */
    Pressed, /**< Active press. */
    Checked, /**< Latched selection. */
    Disabled /**< Unavailable action. */
};

/** \brief Non-owning collection of bitmap variants. Keep source images alive through drawing. */
class Icon
{
public:
    /** \brief Adds a variant or replaces the entry with identical size and mode.
     * \param image Source pixels. \param mode Appearance.
     */
    QOTIK_GUI_EXPORT void add(const Image& image, IconMode mode = IconMode::Normal);
    /** \brief Prevents borrowing temporaries. */
    void add(const Image&&, IconMode = IconMode::Normal) = delete;
    /** \brief Returns true if there are no variants. */
    bool isEmpty() const noexcept
    {
        return m_entries.empty();
    }

    /** \brief Selects the smallest sufficient bitmap, falling back to the largest available.
     * \param size Requested logical dimensions. \param ratio Physical pixels per logical unit.
     * \param mode Preferred variant, falling back to Normal.
     * \return Borrowed image or null when no suitable mode exists.
     */
    QOTIK_GUI_EXPORT const Image* image(SizeF size, float ratio, IconMode mode = IconMode::Normal) const noexcept;

private:
    struct Entry
    {
        const Image* source;
        IconMode     mode;
    };

    std::vector<Entry> m_entries;
};

/** \} */
} // namespace qotik

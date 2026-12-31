/**
 * \file
 * \brief UTF-8 cursor and selection.
 */
#pragma once

#include <algorithm>
#include <qotik/widgets/Widgets.h>
#include <stdexcept>
#include <string>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Stores a directional selection independently of the borrowed text.
 * Supply the same valid UTF-8 string for navigation until the cursor is reset.
 * Invalid byte boundaries throw std::out_of_range. */
class TextCursor
{
public:
    /** \brief Returns the moving byte position. */
    std::size_t position() const noexcept
    {
        return m_position;
    }

    /** \brief Returns the fixed byte position. */
    std::size_t anchor() const noexcept
    {
        return m_anchor;
    }

    /** \brief Returns the inclusive first byte. */
    std::size_t start() const noexcept
    {
        return (std::min)(m_anchor, m_position);
    }

    /** \brief Returns the exclusive last byte. */
    std::size_t end() const noexcept
    {
        return (std::max)(m_anchor, m_position);
    }

    /** \brief Tests whether the range is nonempty. */
    bool hasSelection() const noexcept
    {
        return m_position != m_anchor;
    }

    /** \brief Sets the selected range. \param text Current contents. \param anchor Fixed end.
     * \param position Moving end. */
    void select(const std::string& text, std::size_t anchor, std::size_t position)
    {
        check(text, anchor);
        check(text, position);
        m_anchor   = anchor;
        m_position = position;
    }

    /** \brief Moves directly. \param text Current contents. \param position Target byte.
     * \param extend Retain the previous anchor. */
    void moveTo(const std::string& text, std::size_t position, bool extend = false)
    {
        select(text, extend ? m_anchor : position, position);
    }

    /** \brief Moves one code point or collapses a selection.
     * \param text Current contents. \param forward Move toward the end. \param extend Keep the anchor. */
    void move(const std::string& text, bool forward, bool extend = false)
    {
        if (!extend && hasSelection())
        {
            moveTo(text, forward ? end() : start());
            return;
        }

        check(text, m_position);
        auto at = m_position;
        if (forward)
        {
            if (at < text.size())
            {
                ++at;
            }

            while (at < text.size() && continuation(text[at]))
            {
                ++at;
            }
        }
        else if (at)
        {
            --at;
            while (at && continuation(text[at]))
            {
                --at;
            }
        }

        moveTo(text, at, extend);
    }

private:
    static bool continuation(char c)
    {
        return (c & 0xc0) == 0x80;
    }

    static void check(const std::string& text, std::size_t at)
    {
        if (at > text.size() || (at < text.size() && continuation(text[at])))
        {
            throw std::out_of_range("Invalid text cursor position");
        }
    }

    std::size_t m_position = 0, m_anchor = 0;
};

/** \} */
} // namespace qotik

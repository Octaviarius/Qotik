/**
 * \file
 * \brief Shared UTF-8 documents.
 */
#pragma once
#include <deque>
#include <qotik/core/Signal.h>
#include <qotik/widgets/TextCursor.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Stores text for one or more editors on the GUI thread.
 * Each view maintains its own TextCursor. Apply edits outside change callbacks. */
class TextModel
{
public:
    /** \brief Starts an empty document. \param multiline Allow explicit line breaks. */
    explicit TextModel(bool multiline = false)
        : m_multiline(multiline)
    {
    }

    /** \brief Returns whether this document accepts line breaks. */
    bool isMultiline() const noexcept
    {
        return m_multiline;
    }

    /** \brief Returns the contents until the next edit. */
    const std::string& text() const noexcept
    {
        return m_text;
    }

    /** \brief Resets the document and clears the history of up to 128 edits. \param text Valid UTF-8 compatible with
     * the line mode.
     * \throws std::invalid_argument For invalid input. */
    QOTIK_WIDGETS_EXPORT void setText(const std::string& text);
    /** \brief Replaces a selection or inserts at the caret.
     * \param cursor Byte range in the current text. \param text Replacement in UTF-8.
     * \throws std::invalid_argument For invalid input. \throws std::out_of_range For invalid boundaries. */
    QOTIK_WIDGETS_EXPORT void                     replace(TextCursor cursor, const std::string& text);
    Signal<std::size_t, std::size_t, std::size_t> changed; /**< Start, removed and inserted byte counts after each edit.
                                                            */
    /** \brief Returns whether an edit can be reversed. */
    bool canUndo() const noexcept
    {
        return applied != 0;
    }

    /** \brief Returns whether an edit can be replayed. */
    bool canRedo() const noexcept
    {
        return applied < history.size();
    }

    /** \brief Reverses the last replacement and notifies all views. \return Whether text changed. */
    QOTIK_WIDGETS_EXPORT bool undo();
    /** \brief Replays the next replacement and notifies all views. \return Whether text changed. */
    QOTIK_WIDGETS_EXPORT bool redo();
    /** \brief Discards previous and pending edits without changing the text. */
    void clearHistory() noexcept
    {
        history.clear();
        applied = 0;
    }

    /** \brief Limits the document to a number of Unicode code points, clipping existing text and resetting history.
     * \param count Maximum length or std::string::npos for unlimited. */
    QOTIK_WIDGETS_EXPORT void setMaxLength(std::size_t count);
    /** \brief Returns the shared document limit in code points. */
    std::size_t maxLength() const noexcept
    {
        return limit;
    }

private:
    std::size_t limit = std::string::npos;
    struct Edit
    {
        std::size_t start;
        std::string removed, inserted;
    };

    std::deque<Edit> history;
    std::size_t      applied = 0;

    void        validate(const std::string& value) const;
    const bool  m_multiline;
    std::string m_text;
};

/** \} */
} // namespace qotik

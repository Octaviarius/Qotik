#include <qotik/widgets/TextModel.h>

namespace qotik
{
void TextModel::validate(const std::string& value) const
{
    if (!m_multiline && value.find_first_of("\r\n") != std::string::npos)
    {
        throw std::invalid_argument("Multiline input");
    }

    // Reject overlong encodings, surrogates, malformed continuations and values above U+10FFFF.
    for (std::size_t i = 0; i < value.size();)
    {
        unsigned char lead = value[i++];
        if (lead < 128)
        {
            continue;
        }

        unsigned remaining = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
        if (lead < 0xc2 || lead > 0xf4 || remaining > value.size() - i)
        {
            throw std::invalid_argument("Invalid UTF-8");
        }

        unsigned char second = value[i];
        if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second >= 0xa0) || (lead == 0xf0 && second < 0x90)
            || (lead == 0xf4 && second >= 0x90))
        {
            throw std::invalid_argument("Invalid UTF-8");
        }

        while (remaining--)
        {
            if ((value[i++] & 0xc0) != 0x80)
            {
                throw std::invalid_argument("Invalid UTF-8");
            }
        }
    }
}

void TextModel::setText(const std::string& value)
{
    validate(value);
    clearHistory();
    if (m_text == value)
    {
        return;
    }

    auto removed = m_text.size();
    m_text       = value;
    changed(0, removed, m_text.size());
}

void TextModel::replace(TextCursor cursor, const std::string& value)
{
    cursor.select(m_text, cursor.anchor(), cursor.position());
    validate(value);
    const auto start = cursor.start(), removed = cursor.end() - start, inserted = value.size();
    if (m_text.compare(start, removed, value) == 0)
    {
        return;
    }

    Edit change {start, m_text.substr(start, removed), value};
    history.resize(applied);
    history.push_back(std::move(change));
    m_text.replace(start, removed, history.back().inserted);
    if (history.size() > 128)
    {
        history.pop_front();
    }

    applied = history.size();
    changed(start, removed, inserted);
}

bool TextModel::undo()
{
    if (!canUndo())
    {
        return false;
    }

    const auto& edit = history[applied - 1];
    m_text.replace(edit.start, edit.inserted.size(), edit.removed);
    --applied;
    changed(edit.start, edit.inserted.size(), edit.removed.size());
    return true;
}

bool TextModel::redo()
{
    if (!canRedo())
    {
        return false;
    }

    const auto& edit = history[applied];
    m_text.replace(edit.start, edit.removed.size(), edit.inserted);
    ++applied;
    changed(edit.start, edit.removed.size(), edit.inserted.size());
    return true;
}
} // namespace qotik

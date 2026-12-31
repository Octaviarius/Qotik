#include <algorithm>
#include <cmath>
#include <limits>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/TextEdit.h>
namespace qotik
{
struct TextEdit::Document
{
    struct Block
    {
        std::size_t begin, end;
        float       top, advance;
        TextLayout  layout;
    };

    static constexpr std::size_t shortLimit = 4096;

    // A full-width native measurement can prove that a contiguous range of
    // hard lines already overflows. A nonfinal range excludes the empty line
    // after its last LF. A final range must still end at the end of the text.
    struct Overflow
    {
        std::size_t begin = 0;
        std::size_t end   = 0;

        bool reuse(const std::string& old, const std::string& value)
        {
            const auto length = end - begin;
            const auto tail   = old.size() - begin;
            if (!length || value.size() < length)
            {
                return false;
            }

            const auto matches = [&](std::size_t at) {
                return (!at || value[at - 1] == '\n') && value.compare(at, length, old, begin, length) == 0;
            };

            // Match from the end for edits before the measured range and
            // from the start for edits after it.
            if (value.size() >= tail && matches(value.size() - tail))
            {
                begin = value.size() - tail;
                end   = begin + length;
                return true;
            }

            return end < old.size() && end < value.size() && matches(begin);
        }
    };

    // Keep hard line breaks inside the native layout. This preserves the
    // separate caret and selection positions on either side of a newline.
    static std::size_t boundary(const std::string& value, std::size_t begin, std::size_t limit, int lines = 16)
    {
        for (int i = 0; i < lines; ++i)
        {
            const auto next = value.find('\n', begin);
            if (next == std::string::npos || next + 1 >= limit)
            {
                return limit;
            }

            begin = next + 1;
        }

        return begin;
    }

    static bool simpleText(const std::string& value)
    {
        if (value.size() > shortLimit && boundary(value, 0, value.size()) == value.size())
        {
            return false;
        }

        // Admit printable ASCII, LF and the spacing letters U+0400..U+045F.
        // Every split follows LF. Offsets stay in bytes, including in retained
        // blocks. Other scripts, combining marks and controls use one native layout.
        for (std::size_t i = 0; i < value.size();)
        {
            const auto lead = static_cast<unsigned char>(value[i++]);
            if (lead == '\n' || (lead >= 0x20 && lead <= 0x7e))
            {
                continue;
            }

            if ((lead != 0xd0 && lead != 0xd1) || i == value.size())
            {
                return false;
            }

            const auto next = static_cast<unsigned char>(value[i++]);
            if (next < 0x80 || next > (lead == 0xd0 ? 0xbf : 0x9f))
            {
                return false;
            }
        }

        return true;
    }

    bool sameView(const Font& currentFont, Size size, int barWidth) const
    {
        return font == currentFont && available == size && scrollWidth == barWidth;
    }

    bool shortDocument() const
    {
        return !source.empty() && source.size() <= shortLimit && blocks.size() <= 32;
    }

    Overflow measureOverflow(const std::string& sourceText, float limit) const
    {
        Overflow result;
        result.end = blocks.back().end;

        // Exclude the first paragraph only if the remaining hard lines
        // alone strictly exceed the full viewport height.
        const auto first = sourceText.find('\n');
        if (first != std::string::npos && first + 1 < result.end
            && double(height) > double(limit) + blocks.front().layout.caret(first + 1).y())
        {
            result.begin = first + 1;
        }

        return result;
    }

    Document(const std::string& value, const Font& font, int width, float limit, const Document* previous, bool simple)
        : font(font)
        , width(width)
    {
        // Keep probes and large documents compact. Use smaller blocks for
        // the final layout of short scrolling documents to isolate local edits.
        const bool compact = simple && value.size() <= shortLimit && limit == (std::numeric_limits<float>::max)()
                          && std::count(value.begin(), value.end(), '\n') <= 128;
        const int  lines   = compact ? 4 : 16;
        if (!simple || boundary(value, 0, value.size(), lines) == value.size())
        {
            blocks.push_back({0, value.size(), 0, 0, TextLayout(value, font, float(width))});
            height                 = blocks.front().layout.size().height();
            blocks.front().advance = height;
            if (simple && value.size() <= shortLimit)
            {
                source = value;
            }

            return;
        }

        if (previous && (!(previous->font == font) || previous->width != width || previous->source.empty()))
        {
            previous = nullptr;
        }

        // Match entire unchanged suffix blocks even when an edit inserted or
        // removed hard line breaks. A match must start on a new paragraph.
        std::size_t suffix = value.size();
        std::size_t tail   = previous ? previous->blocks.size() : 0;
        while (tail)
        {
            const auto& block  = previous->blocks[tail - 1];
            const auto  length = block.end - block.begin;
            if (length > suffix || (length < suffix && value[suffix - length - 1] != '\n')
                || value.compare(suffix - length, length, previous->source, block.begin, length) != 0)
            {
                break;
            }

            suffix -= length;
            --tail;
        }

        // Avoid accumulating tiny blocks after repeated prepends.
        if (suffix && suffix < value.size() && boundary(value, 0, value.size(), lines) > suffix)
        {
            const auto& first  = previous->blocks[tail++];
            suffix            += first.end - first.begin;
        }

        if (previous && previous->blocks.size() <= 32)
        {
            blocks.reserve(previous->blocks.size());
        }

        std::size_t begin = 0;
        while (begin < value.size())
        {
            if (begin >= suffix)
            {
                const auto& old = previous->blocks[tail++];
                const auto  end = begin + (old.end - old.begin);
                blocks.push_back({begin, end, height, old.advance, old.layout});
                height += old.advance;
                begin   = end;
            }
            else
            {
                const auto  end      = boundary(value, begin, suffix, lines);
                const auto  index    = blocks.size();
                const auto* old      = index < tail ? &previous->blocks[index] : nullptr;
                const bool  matches  = old && old->end - old->begin == end - begin
                                    && value.compare(begin, end - begin, previous->source, old->begin, end - begin) == 0;
                const auto* prior    = blocks.empty() ? nullptr : &blocks.back();
                const auto  length   = end - begin;
                const bool  repeated = prior && prior->end - prior->begin == length
                                    && value.compare(begin, length, value, prior->begin, length) == 0;
                const auto  native   = matches  ? old->layout :
                                       repeated ? prior->layout :
                                                  TextLayout(value.substr(begin, length), font, float(width));
                // A nonfinal block ends in LF. Its trailing empty line belongs
                // to the next block. Sum unrounded logical heights.
                const float advance  = end == value.size() ? native.size().height() : native.caret(length).y();
                blocks.push_back({begin, end, height, advance, native});
                height += advance;
                begin   = end;
            }

            // The full-width pass can stop once a scrollbar is inevitable.
            if (height > limit)
            {
                return;
            }
        }

        source = value;
    }

    RectF caret(std::size_t offset) const
    {
        auto it = std::upper_bound(blocks.begin(), blocks.end(), offset, [](std::size_t at, const Block& b) {
            return at < b.begin;
        });
        --it;
        auto rect = it->layout.caret(offset - it->begin);
        rect.translate(0, it->top);
        return rect;
    }

    std::vector<Block>::const_iterator blockAt(float position) const
    {
        auto it = std::upper_bound(blocks.begin(), blocks.end(), position, [](float y, const Block& b) {
            return y < b.top;
        });

        if (it != blocks.begin())
        {
            --it;
        }

        return it;
    }

    std::size_t hitTest(PointF point) const
    {
        const auto it = blockAt(point.y());
        return it->begin + it->layout.hitTest({point.x(), point.y() - it->top});
    }

    void highlight(Painter& painter, PointF origin, TextCursor cursor, Color color) const
    {
        const auto clip = painter.clipRect();
        for (auto it = blockAt(clip.top() - origin.y()); it != blocks.end() && it->top + origin.y() < clip.bottom();
             ++it)
        {
            const auto& block = *it;
            auto        first = (std::max)(cursor.start(), block.begin);
            auto        last  = (std::min)(cursor.end(), block.end);
            if (first < last)
            {
                const auto start = PointF(origin.x(), origin.y() + block.top);
                for (auto r : block.layout.selection(first - block.begin, last - block.begin))
                {
                    painter.fillRect(RectF(start + r.topLeft(), r.size()), color);
                }
            }
        }
    }

    void draw(Painter& painter, PointF origin) const
    {
        // Include neighbors at both edges so glyph overhang survives clipping.
        const auto clip = painter.clipRect();
        auto       it   = blockAt(clip.top() - origin.y());
        if (it != blocks.begin())
        {
            --it;
        }

        for (; it != blocks.end(); ++it)
        {
            painter.drawTextLayout({origin.x(), origin.y() + it->top}, it->layout);
            if (it->top + origin.y() >= clip.bottom())
            {
                break;
            }
        }
    }

    Font               font;
    int                width;
    Size               available;
    int                scrollWidth = 0;
    Overflow           overflow;
    std::string        source;
    std::vector<Block> blocks;
    float              height = 0;
};

TextEdit::TextEdit(Widget* parent)
    : LineEdit(parent, true)
{
    bar.setFocusable(false);
    bar.setVisible(false);
    bar.valueChanged.connect([this](int) { update(); });
    reflow();
}

TextEdit::~TextEdit() = default;

Size TextEdit::sizeHint() const
{
    const auto field = LineEdit::sizeHint();
    return {field.width() * 2, field.height() + style().textSize("M").height() * 5};
}

void TextEdit::reflow()
{
    auto      area = style().partRect(Control::LineEdit, StylePart::Contents, styleOption());
    const int pad  = (std::max)(0, area.x() - area.y());
    viewport       = area.adjusted(0, pad, 0, -pad);
    if (viewport.isEmpty())
    {
        paragraph.reset();
        previous.reset();
        bar.setVisible(false);
        return;
    }

    const auto& font        = style().font;
    const auto& value       = text();
    const int   width       = bar.sizeHint().width();
    const int   scrollWidth = width > 0 && width < viewport.width() ? width : 0;
    const bool  compatible  = paragraph && paragraph->sameView(font, viewport.size(), scrollWidth);

    // Both revisions use the same font, viewport and scrollbar width.
    // Retain at most one short revision for undo, redo and repeated assignments.
    if (compatible && previous && previous->source == value)
    {
        paragraph.swap(previous);
    }
    else if (!compatible || paragraph->source.empty() || paragraph->source != value)
    {
        const bool                simple    = Document::simpleText(value);
        const float               unlimited = (std::numeric_limits<float>::max)();
        const float               limit     = scrollWidth ? float(viewport.height()) : unlimited;
        std::unique_ptr<Document> next;
        Document::Overflow        overflow;
        if (compatible && simple && !paragraph->source.empty())
        {
            overflow = paragraph->overflow;
        }

        if (!overflow.end || !overflow.reuse(paragraph->source, value))
        {
            next.reset(new Document(value, font, viewport.width(), limit, paragraph.get(), simple));
            if (next->height > limit)
            {
                overflow = simple ? next->measureOverflow(value, limit) : Document::Overflow();
                next.reset();
            }
        }

        if (!next)
        {
            next.reset(new Document(value, font, viewport.width() - scrollWidth, unlimited, paragraph.get(), simple));
            next->overflow = overflow;
        }

        next->available   = viewport.size();
        next->scrollWidth = scrollWidth;
        if (compatible && paragraph->shortDocument() && next->shortDocument())
        {
            previous = std::move(paragraph);
        }
        else
        {
            previous.reset();
        }

        paragraph = std::move(next);
    }

    const bool overflow = paragraph->width < viewport.width();
    if (overflow)
    {
        bar.setGeometry({viewport.right() - scrollWidth, viewport.y(), scrollWidth, viewport.height()});
        viewport = viewport.adjusted(0, 0, -scrollWidth, 0);
    }

    bar.setPageSize(viewport.height());
    bar.setRange(0, (std::max)(0, static_cast<int>(std::ceil(paragraph->height)) - viewport.height()));
    bar.setVisible(overflow);
    cursorChangeEvent();
    update();
}

void TextEdit::cursorChangeEvent()
{
    preferredX = -1;
    if (!paragraph)
    {
        return;
    }

    const auto caret = paragraph->caret(cursorPosition());
    const int  top = static_cast<int>(std::floor(caret.y())), bottom = static_cast<int>(std::ceil(caret.bottom()));
    bar.setValue((std::min)(top, (std::max)(bar.value(), bottom - viewport.height())));
}

std::size_t TextEdit::positionAt(Point point) const
{
    if (!paragraph)
    {
        return 0;
    }

    return paragraph->hitTest(
        {static_cast<float>(point.x() - viewport.x()), static_cast<float>(point.y() - viewport.y() + bar.value())});
}

Rect TextEdit::inputMethodRect() const
{
    if (!paragraph || isReadOnly())
    {
        return {};
    }

    const auto caret = paragraph->caret(cursorPosition());
    return Rect(viewport.x() + (std::min)(viewport.width() - 1, static_cast<int>(std::round(caret.x()))),
                viewport.y() + static_cast<int>(std::floor(caret.y())) - bar.value(),
                1,
                static_cast<int>(std::ceil(caret.height())))
        .intersected(viewport);
}

void TextEdit::keyPressEvent(const KeyEvent& e)
{
    if (e.key == KeyEvent::Enter && !e.control)
    {
        textInputEvent("\n");
        return;
    }

    if (paragraph
        && (e.key == KeyEvent::Up || e.key == KeyEvent::Down
            || (!e.control && (e.key == KeyEvent::Home || e.key == KeyEvent::End))))
    {
        auto       caret    = paragraph->caret(cursorPosition());
        float      x        = preferredX < 0 ? caret.x() : preferredX;
        float      y        = caret.center().y();
        const bool vertical = e.key == KeyEvent::Up || e.key == KeyEvent::Down;
        if (vertical)
        {
            y = e.key == KeyEvent::Up ? caret.y() - 1 : caret.bottom() + 1;
        }
        else
        {
            x = e.key == KeyEvent::Home ? 0 : static_cast<float>(viewport.width());
        }

        auto pos = paragraph->hitTest({x, y});
        setSelection(e.shift ? textCursor().anchor() : pos, pos);
        if (vertical)
        {
            preferredX = x;
        }

        return;
    }

    LineEdit::keyPressEvent(e);
}

void TextEdit::paintEvent(Painter& painter)
{
    style().drawPrimitive(painter, Primitive::Field, styleOption());
    if (!paragraph)
    {
        return;
    }

    painter.save();
    painter.intersectClipRect(viewport);
    PointF origin(static_cast<float>(viewport.x()), static_cast<float>(viewport.y() - bar.value()));
    auto   current = textCursor();
    if (hasFocus() && current.hasSelection())
    {
        paragraph->highlight(painter, origin, current, palette().textSelection);
    }

    painter.setPen(text().empty() || !isEnabled() ? palette().muted : palette().text);
    if (text().empty() && !placeholderText().empty())
    {
        painter.drawTextLayout(origin,
                               TextLayout(placeholderText(), style().font, static_cast<float>(viewport.width())));
    }
    else
    {
        paragraph->draw(painter, origin);
    }

    if (hasFocus() && !isReadOnly())
    {
        painter.fillRect(inputMethodRect(), palette().caret);
    }

    painter.restore();
}
} // namespace qotik

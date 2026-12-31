#include "Surface.h"

#include <algorithm>
#include <cmath>
#include <dwrite.h>
#include <functional>
#include <qotik/gui/FontMetrics.h>
#include <qotik/gui/TextLayout.h>

namespace qotik
{
namespace
{
    using detail::checkResult;
    using detail::ComPtr;

    struct TextEngine
    {

        struct Line
        {
            Font                      font;
            std::string               text;
            SizeF                     area;
            Alignment                 alignment;
            ComPtr<IDWriteTextLayout> layout;
        };

        // Measurement has a different working set from aligned drawing.
        // Retain only exact short strings and scalar advances for the last
        // measured font. Buckets grow on demand, independently of native layouts.
        struct Width
        {
            std::string text;
            float       value;
        };

        struct Bucket
        {
            std::vector<Width> entries;
            std::size_t        next = 0;
        };

        Font                measured;
        std::vector<Bucket> widths;
        std::vector<Line>   lines;
        std::size_t         nextLine = 0;

        ComPtr<IDWriteFactory>    factory;
        ComPtr<IDWriteTextFormat> format;
        Font                      selected;

        void select(const Font& font)
        {
            detail::application();
            if (format && selected == font)
            {
                return;
            }

            if (!factory)
            {
                checkResult(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                                __uuidof(IDWriteFactory),
                                                reinterpret_cast<IUnknown**>(factory.GetAddressOf())),
                            "DWriteCreateFactory");
            }

            std::wstring family = detail::wide(font.family());
            float        pixels = font.pixelSize();
            if (family.empty() || pixels == 0)
            {
                NONCLIENTMETRICSW settings = {};
                settings.cbSize            = sizeof(settings);
                detail::checkWin32(SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(settings), &settings, 0),
                                   "SystemParametersInfoW");
                if (family.empty())
                {
                    family = settings.lfMessageFont.lfFaceName;
                }

                if (pixels == 0)
                {
                    pixels = std::abs(static_cast<float>(settings.lfMessageFont.lfHeight));
                }
            }

            wchar_t locale[LOCALE_NAME_MAX_LENGTH] = {};
            GetUserDefaultLocaleName(locale, LOCALE_NAME_MAX_LENGTH);
            ComPtr<IDWriteTextFormat> next;
            checkResult(factory->CreateTextFormat(family.c_str(),
                                                  nullptr,
                                                  font.isBold() ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
                                                  font.isItalic() ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL,
                                                  DWRITE_FONT_STRETCH_NORMAL,
                                                  pixels,
                                                  locale,
                                                  next.GetAddressOf()),
                        "CreateTextFormat");
            checkResult(next->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP), "SetWordWrapping");
            selected = font;
            format   = std::move(next);
        }

        ComPtr<IDWriteTextLayout> layout(const Font& font, const std::string& text, float width, float height)
        {
            select(font);
            const auto                value = detail::wide(text);
            ComPtr<IDWriteTextLayout> result;
            checkResult(factory->CreateTextLayout(value.c_str(),
                                                  static_cast<UINT32>(value.size()),
                                                  format.Get(),
                                                  width,
                                                  height,
                                                  result.GetAddressOf()),
                        "CreateTextLayout");
            return result;
        }

        // Only cache short, immutable single lines. Editable paragraphs configure
        // wrapping on their own independent layouts.
        ComPtr<IDWriteTextLayout> line(const Font&        font,
                                       const std::string& text,
                                       SizeF              area      = {},
                                       Alignment          alignment = Alignment::Left)
        {
            detail::application();
            const bool cacheable = text.size() <= 128 && text.find_first_of("\r\n") == std::string::npos;
            if (cacheable)
            {
                for (const auto& item : lines)
                {
                    if (item.area == area && item.alignment == alignment && item.text == text && item.font == font)
                    {
                        return item.layout;
                    }
                }
            }

            auto result = layout(font, text, area.width(), area.height());
            if (!area.isEmpty())
            {
                const auto horizontal = alignment == Alignment::Center ? DWRITE_TEXT_ALIGNMENT_CENTER :
                                        alignment == Alignment::Right  ? DWRITE_TEXT_ALIGNMENT_TRAILING :
                                                                         DWRITE_TEXT_ALIGNMENT_LEADING;
                checkResult(result->SetTextAlignment(horizontal), "SetTextAlignment");
                checkResult(result->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER), "SetParagraphAlignment");
            }

            if (cacheable)
            {
                constexpr std::size_t capacity = 64;
                Line                  entry {font, text, area, alignment, result};
                if (lines.size() < capacity)
                {
                    lines.push_back(std::move(entry));
                }
                else
                {
                    lines[nextLine] = std::move(entry);
                    nextLine        = (nextLine + 1) % capacity;
                }
            }

            return result;
        }

        float advance(const Font& font, const std::string& text)
        {
            if (text.size() > 64)
            {
                return measure(font, text).widthIncludingTrailingWhitespace;
            }

            detail::application();
            if (widths.empty() || !(measured == font))
            {
                widths.clear();
                measured = font;
                widths.resize(64);
            }

            auto& bucket = widths[std::hash<std::string>()(text) % widths.size()];
            for (const auto& entry : bucket.entries)
            {
                if (entry.text == text)
                {
                    return entry.value;
                }
            }

            const auto value = measure(font, text).widthIncludingTrailingWhitespace;
            if (bucket.entries.size() < 8)
            {
                bucket.entries.push_back({text, value});
            }
            else
            {
                bucket.entries[bucket.next] = {text, value};
                bucket.next                 = (bucket.next + 1) % bucket.entries.size();
            }

            return value;
        }

        DWRITE_TEXT_METRICS measure(const Font& font, const std::string& text)
        {
            DWRITE_TEXT_METRICS metrics;
            checkResult(line(font, text)->GetMetrics(&metrics), "GetMetrics");
            return metrics;
        }
    };

    thread_local TextEngine engine;
} // namespace

void detail::releaseFonts() noexcept
{
    engine.lines.clear();
    engine.widths.clear();
    engine.nextLine = 0;
    engine.format.Reset();
    engine.factory.Reset();
}

FontMetrics::FontMetrics(const Font& font)
    : m_font(font)
{
    DWRITE_LINE_METRICS metrics;
    UINT32              count = 0;
    checkResult(engine.line(font, "Hg")->GetLineMetrics(&metrics, 1, &count), "GetLineMetrics");
    m_ascent = metrics.baseline;
    m_height = metrics.height;
}

float FontMetrics::horizontalAdvance(const std::string& text) const
{
    return engine.advance(m_font, text);
}

RectF FontMetrics::boundingRect(const std::string& text) const
{
    const auto metrics = engine.measure(m_font, text);
    return {metrics.left, metrics.top, metrics.width, metrics.height};
}

void Painter::setFont(const Font& font)
{
    d->state.font = font;
}

Font Painter::font() const
{
    return d->state.font;
}

void Painter::drawText(RectF rect, Alignment alignment, const std::string& text)
{
    if (rect.isEmpty() || text.empty() || !pen().color().alpha())
    {
        return;
    }

    const auto layout   = engine.line(d->state.font, text, rect.size(), alignment);
    bool       remember = false;
    if (!d->drawing && text.size() <= 128 && d->reuseText(rect.topLeft(), layout.Get(), pen().color(), remember))
    {
        return;
    }

    d->target->DrawTextLayout(detail::point(rect.topLeft()),
                              layout.Get(),
                              d->ink(pen().color()),
                              D2D1_DRAW_TEXT_OPTIONS_CLIP);
    d->capture = remember;
}

struct TextLayout::Data
{
    ComPtr<IDWriteTextLayout> layout;
    std::vector<std::size_t>  offsets;

    UINT32 position(std::size_t byte) const
    {
        auto it = std::lower_bound(offsets.begin(), offsets.end(), byte);
        if (it == offsets.end() || *it != byte)
        {
            throw std::out_of_range("Invalid UTF-8 boundary");
        }

        return static_cast<UINT32>(it - offsets.begin());
    }
};

TextLayout::TextLayout(const std::string& text, const Font& font, float width)
{
    if (!std::isfinite(width) || width < 0)
    {
        throw std::invalid_argument("Invalid wrap width");
    }

    auto data    = std::make_shared<Data>();
    data->layout = width > 0 ? engine.layout(font, text, width, 0) : engine.line(font, text);
    if (width > 0)
    {
        checkResult(data->layout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP), "SetWordWrapping");
    }

    // Both UTF-16 code units of a supplementary character map to its leading byte.
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const auto byte = static_cast<unsigned char>(text[i]);
        if ((byte & 0xc0) != 0x80)
        {
            data->offsets.push_back(i);
        }

        if (byte >= 0xf0)
        {
            data->offsets.push_back(i);
        }
    }

    data->offsets.push_back(text.size());
    d = std::move(data);
}

SizeF TextLayout::size() const
{
    DWRITE_TEXT_METRICS metrics;
    checkResult(d->layout->GetMetrics(&metrics), "GetMetrics");
    return {metrics.widthIncludingTrailingWhitespace, metrics.height};
}

RectF TextLayout::caret(std::size_t offset) const
{
    float                   x, y;
    DWRITE_HIT_TEST_METRICS hit;
    checkResult(d->layout->HitTestTextPosition(d->position(offset), FALSE, &x, &y, &hit), "HitTestTextPosition");
    return {x, y, 1, hit.height};
}

std::size_t TextLayout::hitTest(PointF point) const
{
    BOOL                    trailing, inside;
    DWRITE_HIT_TEST_METRICS hit;
    checkResult(d->layout->HitTestPoint(point.x(), point.y(), &trailing, &inside, &hit), "HitTestPoint");
    return d->offsets.at(hit.textPosition + (trailing ? hit.length : 0));
}

std::vector<RectF> TextLayout::selection(std::size_t anchor, std::size_t cursor) const
{
    auto start  = d->position((std::min)(anchor, cursor));
    auto length = d->position((std::max)(anchor, cursor)) - start;
    if (!length)
    {
        return {};
    }

    UINT32 count  = 0;
    auto   result = d->layout->HitTestTextRange(start, length, 0, 0, nullptr, 0, &count);
    if (result != E_NOT_SUFFICIENT_BUFFER)
    {
        checkResult(result, "HitTestTextRange");
    }

    std::vector<DWRITE_HIT_TEST_METRICS> hits(count);
    checkResult(d->layout->HitTestTextRange(start, length, 0, 0, hits.data(), count, &count), "HitTestTextRange");
    std::vector<RectF> rectangles;
    for (const auto& hit : hits)
    {
        rectangles.emplace_back(hit.left, hit.top, (std::max)(hit.width, 1.0f), hit.height);
    }

    return rectangles;
}

void Painter::drawTextLayout(PointF origin, const TextLayout& layout)
{
    d->target->DrawTextLayout(detail::point(origin), layout.d->layout.Get(), d->ink(pen().color()));
}
} // namespace qotik

#include "Surface.h"

#include <dwrite.h>
#include <qotik/gui/FontMetrics.h>

namespace qotik
{
namespace
{
    using detail::checkResult;
    using detail::ComPtr;

    struct TextEngine
    {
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

        DWRITE_TEXT_METRICS measure(const Font& font, const std::string& text)
        {
            DWRITE_TEXT_METRICS metrics;
            checkResult(layout(font, text, 0, 0)->GetMetrics(&metrics), "GetMetrics");
            return metrics;
        }
    };

    thread_local TextEngine engine;
} // namespace

void detail::releaseFonts() noexcept
{
    engine.format.Reset();
    engine.factory.Reset();
}

FontMetrics::FontMetrics(const Font& font)
    : m_font(font)
{
    DWRITE_LINE_METRICS metrics;
    UINT32              count = 0;
    checkResult(engine.layout(font, "Hg", 0, 0)->GetLineMetrics(&metrics, 1, &count), "GetLineMetrics");
    m_ascent = metrics.baseline;
    m_height = metrics.height;
}

float FontMetrics::horizontalAdvance(const std::string& text) const
{
    return engine.measure(m_font, text).widthIncludingTrailingWhitespace;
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

    auto       layout     = engine.layout(d->state.font, text, rect.width(), rect.height());
    const auto horizontal = alignment == Alignment::Center ? DWRITE_TEXT_ALIGNMENT_CENTER :
                            alignment == Alignment::Right  ? DWRITE_TEXT_ALIGNMENT_TRAILING :
                                                             DWRITE_TEXT_ALIGNMENT_LEADING;
    checkResult(layout->SetTextAlignment(horizontal), "SetTextAlignment");
    checkResult(layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER), "SetParagraphAlignment");
    d->target->DrawTextLayout(detail::point(rect.topLeft()),
                              layout.Get(),
                              d->ink(pen().color()),
                              D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
} // namespace qotik

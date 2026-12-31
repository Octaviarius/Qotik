#include <algorithm>
#include <qotik/gui/Icon.h>
namespace qotik
{
void Icon::add(const Image& image, IconMode mode)
{
    for (auto& entry : m_entries)
    {
        if (entry.mode == mode && entry.source->size() == image.size())
        {
            entry.source = &image;
            return;
        }
    }

    m_entries.push_back({&image, mode});
}

const Image* Icon::image(SizeF size, float ratio, IconMode mode) const noexcept
{
    if (size.isEmpty() || !(ratio > 0))
    {
        return nullptr;
    }

    const Image* best  = nullptr;
    float        score = 0;
    for (const auto& entry : m_entries)
    {
        if (entry.mode != mode)
        {
            continue;
        }

        const auto  pixels = entry.source->size();
        const float fit    = (std::min)(pixels.width() / size.width(), pixels.height() / size.height());
        if (!best || (score < ratio ? fit > score : fit >= ratio && fit < score))
        {
            best  = entry.source;
            score = fit;
        }
    }

    return !best && mode != IconMode::Normal ? image(size, ratio) : best;
}
} // namespace qotik

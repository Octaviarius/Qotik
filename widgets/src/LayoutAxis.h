#pragma once
#include <qotik/widgets/Widget.h>
namespace qotik
{
namespace detail
{
    struct Track
    {
        int  minimum = 0;
        int  extent  = 0;
        int  maximum = 0;
        int  weight  = 0;
        int  offset  = 0;
        void include(const Widget& w, bool horizontal)
        {
            const auto& policy = w.sizePolicy();
            const auto  mode   = horizontal ? policy.horizontal : policy.vertical;
            const auto  axis   = [horizontal](Size s) { return horizontal ? s.width() : s.height(); };
            const int   hint   = axis(w.preferredSize());
            minimum            = (std::max)(minimum, mode == Policy::Fixed ? hint : axis(policy.minimum));
            extent             = (std::max)(extent, hint);
            maximum            = (std::max)(maximum, mode == Policy::Fixed ? hint : axis(policy.maximum));
            if (mode == Policy::Expanding)
            {
                weight = (std::max)(weight, policy.stretch);
            }
        }
    };

    using Tracks = std::vector<Track>;
    inline int length(const Tracks& tracks, int gap)
    {
        int result = tracks.empty() ? 0 : -gap;
        for (const auto& track : tracks)
        {
            result += track.extent + gap;
        }

        return result;
    }

    inline void distribute(Tracks& tracks, int available, int gap)
    {
        int delta = available - length(tracks, gap);
        while (delta != 0)
        {
            const bool grow     = delta > 0;
            const auto eligible = [grow](const Track& t) { return grow ? t.extent < t.maximum : t.extent > t.minimum; };
            long long  total    = 0;
            int        count    = 0;
            for (const auto& t : tracks)
            {
                if (eligible(t))
                {
                    total += t.weight;
                    ++count;
                }
            }

            if (!count)
            {
                break;
            }

            const bool weighted = grow && total > 0;
            if (!weighted)
            {
                total = count;
            }

            for (auto& t : tracks)
            {
                if (!eligible(t))
                {
                    continue;
                }

                int weight = weighted ? t.weight : 1;
                if (!weight)
                {
                    continue;
                }

                const int share       = static_cast<int>(static_cast<long long>(delta) * weight / total);
                int       difference  = (std::min)(t.maximum - t.extent, (std::max)(t.minimum - t.extent, share));
                t.extent             += difference;
                delta                -= difference;
                total                -= weight;
            }
        }

        int offset = 0;
        for (auto& t : tracks)
        {
            t.offset  = offset;
            offset   += t.extent + gap;
        }
    }
} // namespace detail
} // namespace qotik

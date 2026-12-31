#pragma once

#include <qotik/gui/Rect.h>
#include <vector>

namespace qotik
{
namespace detail
{
    // A dependency describes all pixels sampled by one or more glass elements.
    // Disjoint groups survive unrelated paint events. A repaint consumes its
    // groups and registers the effects still visible in the new frame.
    class BackdropRegions
    {
    public:
        void add(Rect sample)
        {
            if (sample.isEmpty())
            {
                return;
            }

            sample = consume(sample);
            if (m_regions.size() == 64)
            {
                // Bound both storage and intersection scans for fragmented scenes.
                for (const auto& region : m_regions)
                {
                    sample = sample.united(region);
                }

                m_regions.clear();
            }

            m_regions.push_back(sample);
        }

        Rect repaint(Rect damage, Rect client) noexcept
        {
            if (damage == client)
            {
                m_regions.clear();
                return client;
            }

            return consume(damage).intersected(client);
        }

    private:
        Rect consume(Rect area) noexcept
        {
            for (std::size_t i = 0; i < m_regions.size();)
            {
                if (area.intersected(m_regions[i]).isEmpty())
                {
                    ++i;
                    continue;
                }

                const auto expanded = area.united(m_regions[i]);
                m_regions[i]        = m_regions.back();
                m_regions.pop_back();

                // A larger bounding rectangle can reach a group already visited.
                // Otherwise recheck the group just moved into this slot.
                if (area != expanded)
                {
                    area = expanded;
                    i    = 0;
                }
            }

            return area;
        }

        std::vector<Rect> m_regions;
    };
} // namespace detail
} // namespace qotik

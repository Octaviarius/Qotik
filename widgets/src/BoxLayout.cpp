#include "LayoutAxis.h"

#include <qotik/widgets/BoxLayout.h>
#include <stdexcept>
namespace qotik
{
BoxLayout::BoxLayout(Orientation direction, int spacing, Margins margins)
    : Layout(margins)
    , horizontal(direction == Orientation::Horizontal)
    , gap(spacing)
{
    if (gap < 0)
    {
        throw std::invalid_argument("Negative spacing");
    }
}

Size BoxLayout::measure(const std::vector<Widget*>& items) const
{
    int along = items.empty() ? 0 : -gap, across = 0;
    for (auto* item : items)
    {
        const auto s  = item->preferredSize();
        along        += gap + (horizontal ? s.width() : s.height());
        across        = (std::max)(across, horizontal ? s.height() : s.width());
    }

    return horizontal ? Size(along, across) : Size(across, along);
}

void BoxLayout::arrange(const std::vector<Widget*>& items, Rect area) const
{
    detail::Tracks tracks(items.size());
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        tracks[i].include(*items[i], horizontal);
    }

    detail::distribute(tracks, horizontal ? area.width() : area.height(), gap);
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const auto& t = tracks[i];
        place(*items[i],
              horizontal ? Rect(area.x() + t.offset, area.y(), t.extent, area.height()) :
                           Rect(area.x(), area.y() + t.offset, area.width(), t.extent));
    }
}

BoxLayout::~BoxLayout() = default;
} // namespace qotik

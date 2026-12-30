#include "LayoutAxis.h"

#include <qotik/widgets/GridLayout.h>
#include <stdexcept>
namespace qotik
{
namespace
{
    struct Grid
    {
        detail::Tracks columns, rows;
        Grid(std::size_t n, const std::vector<Widget*>& items)
            : columns((std::min)(items.size(), n))
            , rows((items.size() + n - 1) / n)
        {
            for (std::size_t i = 0; i < items.size(); ++i)
            {
                columns[i % n].include(*items[i], true);
                rows[i / n].include(*items[i], false);
            }
        }
    };
} // namespace
GridLayout::GridLayout(int columns, int spacing, Margins margins)
    : Layout(margins)
    , count(columns)
    , gap(spacing)
{
    if (columns <= 0 || spacing < 0)
    {
        throw std::invalid_argument("Invalid grid dimensions");
    }
}

Size GridLayout::measure(const std::vector<Widget*>& items) const
{
    const Grid grid(count, items);
    return {detail::length(grid.columns, gap), detail::length(grid.rows, gap)};
}

void GridLayout::arrange(const std::vector<Widget*>& items, Rect area) const
{
    Grid grid(count, items);
    detail::distribute(grid.columns, area.width(), gap);
    detail::distribute(grid.rows, area.height(), gap);
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const auto& column = grid.columns[i % count];
        const auto& row    = grid.rows[i / count];
        place(*items[i], {area.x() + column.offset, area.y() + row.offset, column.extent, row.extent});
    }
}

GridLayout::~GridLayout() = default;
} // namespace qotik

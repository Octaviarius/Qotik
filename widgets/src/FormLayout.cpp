#include "LayoutAxis.h"

#include <qotik/widgets/FormLayout.h>
#include <stdexcept>
namespace qotik
{
namespace
{
    struct Form
    {
        int            labels = 0, fields = 0, span = 0;
        detail::Tracks rows;
        explicit Form(const std::vector<Widget*>& items)
            : rows((items.size() + 1) / 2)
        {
            for (std::size_t i = 0; i < items.size(); ++i)
            {
                auto& column = i % 2 ? fields : i + 1 == items.size() ? span : labels;
                column       = (std::max)(column, items[i]->preferredSize().width());
                rows[i / 2].include(*items[i], false);
            }
        }
    };
} // namespace

FormLayout::FormLayout(int spacing, Margins margins)
    : Layout(margins)
    , m_gap(spacing)
{
    if (spacing < 0)
    {
        throw std::invalid_argument("Negative form spacing");
    }
}

Size FormLayout::measure(const std::vector<Widget*>& items) const
{
    Form f(items);
    return {(std::max)(f.span, f.labels + f.fields + (items.size() > 1 ? m_gap : 0)), detail::length(f.rows, m_gap)};
}

void FormLayout::arrange(const std::vector<Widget*>& items, Rect area) const
{
    Form f(items);
    detail::distribute(f.rows, (std::min)(area.height(), detail::length(f.rows, m_gap)), m_gap);
    const int gap   = (std::min)(m_gap, area.width());
    const int label = (std::min)(f.labels, area.width() - gap);
    for (std::size_t i = 0; i < items.size(); i += 2)
    {
        const auto& row  = f.rows[i / 2];
        const int   y    = area.y() + row.offset;
        const bool  pair = i + 1 < items.size();
        place(*items[i], {area.x(), y, pair ? label : area.width(), row.extent});
        if (pair)
        {
            place(*items[i + 1], {area.x() + label + gap, y, area.width() - label - gap, row.extent});
        }
    }
}

FormLayout::~FormLayout() = default;
} // namespace qotik

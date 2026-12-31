#include <qotik/widgets/TreeView.h>

namespace qotik
{
ModelIndex TreeView::cell(int row, int column) const
{
    return row >= 0 && row < rowCount() && column == 0 ? rows[row].index : ModelIndex();
}

int TreeView::rowFor(ModelIndex index) const
{
    const auto found = positions.find(index.id);
    return found == positions.end() || rows[found->second].index != index ? -1 : found->second;
}

void TreeView::refresh(bool reset)
{
    if (reset)
    {
        expanded.clear();
    }

    if (editor())
    {
        editor()->setVisible(false);
    }

    // rowsInserted preserves existing sibling indices. Without expanded
    // branches the visible prefix is already complete, and hidden inserts
    // only require repainting the disclosure arrow. Collapsing the last
    // open branch leaves more visible rows than roots and forces a rebuild.
    const int roots = model() ? model()->rowCount() : 0;
    if (reset || !expanded.empty() || rowCount() > roots
        || (!rows.empty() && (rows.back().depth != 0 || rows.back().index.row != rowCount() - 1)))
    {
        rows.clear();
        positions.clear();
    }

    if (rowCount() < roots)
    {
        struct Level
        {
            ModelIndex parent;
            int        next;
            int        count;
        };

        // During initial attachment the root count is known. Retain
        // geometric growth for subsequent single-row insertions.
        if (rows.empty() && std::size_t(roots) > rows.capacity())
        {
            rows.reserve(roots);
            positions.reserve(roots);
        }

        Level              level {{}, rowCount(), roots};
        std::vector<Level> ancestors;
        for (;;)
        {
            if (level.next >= level.count)
            {
                if (ancestors.empty())
                {
                    break;
                }

                level = ancestors.back();
                ancestors.pop_back();
                continue;
            }

            const auto index = model()->index(level.next++, 0, level.parent);
            if (!index.isValid() || !positions.emplace(index.id, rowCount()).second)
            {
                continue;
            }

            try
            {
                rows.push_back({index, static_cast<int>(ancestors.size())});
            }
            catch (...)
            {
                positions.erase(index.id);
                throw;
            }

            if (!expanded.empty() && isExpanded(index))
            {
                ancestors.push_back(level);
                level = {index, 0, model()->rowCount(index)};
            }
        }
    }

    ItemView::refresh(reset);
}

void TreeView::setExpanded(ModelIndex index, bool open)
{
    if (rowFor(index) < 0 || isExpanded(index) == open || !model()->rowCount(index))
    {
        return;
    }

    if (open)
    {
        expanded.insert(index.id);
    }
    else
    {
        expanded.erase(index.id);
    }

    refresh(false);
    if (currentIndex().isValid() && rowFor(currentIndex()) < 0)
    {
        setCurrentIndex(index);
    }
}

Rect TreeView::arrow(int row) const
{
    const int side = (std::min)(rowHeight(), int(style().metric(Metric::IndicatorSize)));
    return {rows[row].depth * side, (row - firstRow()) * rowHeight() + (rowHeight() - side) / 2, side, side};
}

void TreeView::drawCell(Painter& p, Rect area, ModelIndex index) const
{
    const auto mark = arrow(rowFor(index));
    if (model()->rowCount(index))
    {
        MarkOption option;
        initStyleOption(option);
        option.rect      = mark;
        option.element   = Primitive::Indicator;
        option.direction = isExpanded(index) ? Direction::Down : Direction::Right;
        style().drawPrimitive(p, Primitive::Arrow, option);
    }

    const auto text = area.adjusted(mark.right(), 0, 0, 0);
    if (!text.isEmpty())
    {
        ItemView::drawCell(p, text, index);
    }
}

void TreeView::mousePressEvent(const WidgetMouseEvent& event)
{
    const auto item   = indexAt(event.position);
    const int  row    = rowFor(item);
    const bool toggle = event.button == MouseButton::Left && row >= 0 && arrow(row).contains(event.position);
    ItemView::mousePressEvent(event);
    if (toggle)
    {
        setExpanded(item, !isExpanded(item));
    }
}

void TreeView::keyPressEvent(const KeyEvent& event)
{
    const auto item = currentIndex();
    if (item.isValid() && event.key == KeyEvent::Right)
    {
        if (!isExpanded(item))
        {
            setExpanded(item, true);
        }
        else
        {
            setCurrentIndex(model()->index(0, 0, item));
        }
    }
    else if (item.isValid() && event.key == KeyEvent::Left)
    {
        if (isExpanded(item))
        {
            setExpanded(item, false);
        }
        else if (model()->parent(item).isValid())
        {
            setCurrentIndex(model()->parent(item));
        }
    }
    else
    {
        ItemView::keyPressEvent(event);
    }
}

TreeView::TreeView(Widget* parent)
    : ItemView(parent)
{
}

TreeView::~TreeView() = default;
} // namespace qotik

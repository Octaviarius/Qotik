#include <qotik/gui/Painter.h>
#include <qotik/widgets/ItemView.h>
namespace qotik
{
ItemView::ItemView(Widget* parent)
    : Widget(parent)
{
    setFocusable(true);
}

ItemView::~ItemView() = default;
void ItemView::setModel(std::shared_ptr<ItemModel> next)
{
    if (source == next)
    {
        return;
    }

    dataConnection.disconnect();
    insertConnection.disconnect();
    resetConnection.disconnect();
    source = std::move(next);
    if (source)
    {
        dataConnection   = source->dataChanged.connect([this](ModelIndex index) { update(visualRect(index)); });
        insertConnection = source->rowsInserted.connect([this]() { refresh(false); });
        resetConnection  = source->reset.connect([this]() { refresh(true); });
    }

    refresh(true);
}

void ItemView::refresh(bool reset)
{
    setFirstRow(reset ? 0 : first);
    update();
}

void ItemView::setFirstRow(int row)
{
    const int page = (std::max)(1, size().height() / rowHeight());
    const int next = (std::max)(0, (std::min)(row, rowCount() - page));
    if (next == first)
    {
        return;
    }

    first = next;
    update();
}

void ItemView::wheelEvent(const WidgetMouseEvent& e)
{
    const long long amount = remainder + static_cast<long long>(e.wheelDelta);
    remainder              = static_cast<int>(amount % 120);
    setFirstRow(static_cast<int>((std::min<long long>)(INT_MAX, first - amount / 120)));
}

Rect ItemView::bounds(int row, int column) const
{
    const int       columns = columnCount();
    const long long width   = size().width();
    const int       left    = static_cast<int>(width * column / columns);
    return {left, (row - first) * rowHeight(), static_cast<int>(width * (column + 1) / columns) - left, rowHeight()};
}

ModelIndex ItemView::indexAt(Point p) const
{
    if (!model() || !rect().contains(p) || columnCount() < 1)
    {
        return {};
    }

    const int row    = first + p.y() / rowHeight();
    const int column = static_cast<int>(((static_cast<long long>(p.x()) + 1) * columnCount() - 1) / size().width());
    return row < rowCount() ? cell(row, column) : ModelIndex();
}

Rect ItemView::visualRect(ModelIndex index) const
{
    if (!index.isValid() || index.model != model() || index.column >= columnCount())
    {
        return {};
    }

    const int row = rowFor(index);
    if (row < first || row >= rowCount() || row - first > size().height() / rowHeight()
        || cell(row, index.column) != index)
    {
        return {};
    }

    return bounds(row, index.column).intersected(rect());
}

void ItemView::paintEvent(Painter& p)
{
    style().drawPanel(p, rect(), states());
    for (int row = first; row < rowCount() && (row - first) * rowHeight() < size().height(); ++row)
    {
        for (int column = 0; column < columnCount(); ++column)
        {
            const auto area = bounds(row, column);
            if (!p.clipRect().intersected(RectF(area)).isEmpty())
            {
                drawCell(p, area, cell(row, column));
            }
        }
    }
}

void ItemView::drawCell(Painter& p, Rect area, ModelIndex index) const
{
    style().drawText(p, area.adjusted(style().metrics.padding, 0, 0, 0), states(), model()->data(index));
}
} // namespace qotik

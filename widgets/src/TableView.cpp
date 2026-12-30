#include <qotik/widgets/TableView.h>

namespace qotik
{
void TableView::drawCell(Painter& painter, Rect area, ModelIndex index) const
{
    ItemView::drawCell(painter, area, index);
    if (grid && !area.isEmpty())
    {
        const auto& s = style();
        s.drawSeparator(painter, {area.left(), area.bottom() - 1, area.width(), 1}, states());
        s.drawSeparator(painter, {area.right() - 1, area.top(), 1, area.height()}, states());
    }
}

TableView::TableView(Widget* parent)
    : ItemView(parent)
{
}

TableView::~TableView() = default;
} // namespace qotik

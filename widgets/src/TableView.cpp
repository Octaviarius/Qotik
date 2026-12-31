#include <qotik/widgets/TableView.h>

namespace qotik
{
void TableView::drawCell(Painter& painter, Rect area, ModelIndex index) const
{
    ItemView::drawCell(painter, area, index);
    if (grid && !area.isEmpty())
    {
        const auto& s = style();

        StyleOption line;
        initStyleOption(line);
        line.rect = {area.left(), area.bottom() - 1, area.width(), 1};
        s.drawPrimitive(painter, Primitive::Separator, line);
        line.rect = {area.right() - 1, area.top(), 1, area.height()};
        s.drawPrimitive(painter, Primitive::Separator, line);
    }
}

TableView::TableView(Widget* parent)
    : ItemView(parent)
{
}

TableView::~TableView() = default;
} // namespace qotik

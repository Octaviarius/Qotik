#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/TableView.h>
#include <qotik/widgets/WidgetWindow.h>
#include <vector>

using namespace qotik;
struct Probe : TableView
{
    using TableView::TableView;

    using TableView::keyPressEvent;
};

struct GridStyle : CommonStyle
{
    mutable std::vector<Rect> lines;

    void drawPrimitive(Painter& painter, Primitive type, const StyleOption& option) const override
    {
        if (type == Primitive::Separator)
        {
            lines.push_back(option.rect);
        }

        CommonStyle::drawPrimitive(painter, type, option);
    }
};

struct DamageTable : TableView
{
    using TableView::paintEvent;

    mutable int                     columnQueries = 0;
    mutable int                     rowQueries    = 0;
    mutable std::vector<ModelIndex> cells;

    int columnCount() const override
    {
        ++columnQueries;
        return TableView::columnCount();
    }

    int rowCount() const override
    {
        ++rowQueries;
        return TableView::rowCount();
    }

    void drawCell(Painter& painter, Rect area, ModelIndex index) const override
    {
        cells.push_back(index);
        TableView::drawCell(painter, area, index);
    }
};

bool checkDamage(int columns)
{
    GridStyle   style;
    DamageTable table;
    table.setStyle(&style);
    table.resize({101, 85});
    const auto model = std::make_shared<StringModel>(columns);
    for (int row = 0; row < 10; ++row)
    {
        model->appendRow({});
    }

    table.setModel(model);
    table.setFirstRow(3);
    const int   width  = table.verticalBar().geometry().left();
    const int   height = table.rowHeight();
    const float x = static_cast<float>(width / 3), y = static_cast<float>(height);
    Image       image(table.size());
    for (const RectF damage : {RectF(table.rect()),
                               RectF(x - 1, y - 1, 1, 1),
                               RectF(x, y, 1, 1),
                               RectF(x - .25f, y - .5f, .5f, 1),
                               RectF(0, 2 * y, 1, 1),
                               RectF(float(width) - 1, 0, 5, 3),
                               RectF(float(width), 0, 2, 2),
                               RectF()})
    {
        table.cells.clear();
        style.lines.clear();
        table.columnQueries = table.rowQueries = 0;
        {
            Painter p(image);
            p.intersectClipRect(damage);
            table.paintEvent(p);
        }

        // Compare the optimized traversal against exhaustive cell intersection.
        std::vector<ModelIndex> expected;
        std::vector<Rect>       separators;
        for (int row = 3; row < 10; ++row)
        {
            for (int col = 0; col < columns; ++col)
            {
                const int  left = width * col / columns, right = width * (col + 1) / columns;
                const Rect area(left, (row - 3) * height, right - left, height);
                if (!RectF(area).intersected(damage).isEmpty())
                {
                    expected.push_back(model->index(row, col));
                    separators.emplace_back(left, area.bottom() - 1, area.width(), 1);
                    separators.emplace_back(right - 1, area.top(), 1, height);
                }
            }
        }

        if (table.cells != expected || style.lines != separators || table.columnQueries > 1 || table.rowQueries > 1)
        {
            return false;
        }
    }

    return true;
}

int main()
{
    Application app;
    if (!checkDamage(3) || !checkDamage(4096))
    {
        return 5;
    }

    WidgetWindow w;
    Probe        table(&w.root());
    table.resize({101, 72});
    auto model = std::make_shared<StringModel>(3);
    model->appendRow({"A", "B", "C"});
    model->appendRow({"D", "E", "F"});
    table.setModel(model);
    for (int x = 0; x < 101; ++x)
    {
        auto index = table.indexAt({x, 38});
        if (!table.visualRect(index).contains({x, 38}) || index.row != 1)
        {
            return 1;
        }
    }

    table.setCurrentIndex(model->index(0, 1));
    table.keyPressEvent({KeyEvent::Right, false, false, false, false});
    if (table.currentIndex() != model->index(0, 2))
    {
        return 2;
    }

    model->appendRow({"G", "H", "I"});
    const int right = table.verticalBar().geometry().left();
    if (!table.verticalBar().isVisible() || table.visualRect(model->index(1, 2)).right() != right
        || table.indexAt({right - 1, 38}) != model->index(1, 2) || table.indexAt({right, 38}).isValid())
    {
        return 4;
    }

    w.show();
    app.eventLoop().processEvents();
    table.setGridVisible(false);
    return !table.isGridVisible() && table.columnCount() == 3 ? 0 : 3;
}

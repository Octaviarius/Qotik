#include <qotik/core/Application.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/TableView.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Probe : TableView
{
    using TableView::TableView;

    using TableView::keyPressEvent;
};

int main()
{
    Application  app;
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

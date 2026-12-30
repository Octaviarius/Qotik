#include <qotik/core/Application.h>
#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

int main()
{
    Application app;
    auto        model = std::make_shared<StringModel>();
    for (int i = 0; i < 100; ++i)
    {
        model->appendRow({std::to_string(i)});
    }

    WidgetWindow w;
    ItemView     view(&w.root());
    view.resize({101, 72});
    view.setModel(model);
    view.setFirstRow(200);
    if (view.firstRow() != 98 || view.indexAt({20, 37}) != model->index(99)
        || view.visualRect(model->index(98)) != Rect(0, 0, 101, 36))
    {
        return 1;
    }

    w.show();
    app.eventLoop().processEvents();
    model->clear();
    if (view.firstRow() != 0 || view.indexAt({2, 2}).isValid())
    {
        return 2;
    }

    view.setModel(nullptr);
    model->appendRow({"A"});
    return view.rowCount() == 0 ? 0 : 3;
}

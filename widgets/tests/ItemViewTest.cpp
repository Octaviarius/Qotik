#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
    using WidgetWindow::wheelEvent;
};

int main()
{
    Application app;
    auto        model = std::make_shared<StringModel>();
    for (int i = 0; i < 100; ++i)
    {
        model->appendRow({std::to_string(i)});
    }

    CommonStyle compact;
    Host        w;
    ItemView    view(&w.root());
    view.resize({101, 72});
    view.setModel(model);
    const auto& bar   = view.verticalBar();
    const int   width = view.size().width() - bar.sizeHint().width();
    if (!bar.isVisible() || bar.geometry() != Rect(width, 0, 101 - width, 72) || bar.pageSize() != 2
        || bar.maximum() != 98 || view.indexAt({width, 20}).isValid() || w.widgetAt({width + 5, 10}).widget != &bar)
    {
        return 4;
    }

    const auto start = bar.mapToWindow(bar.handleRect().center());
    w.mousePressEvent({start, MouseButton::Left, 0});
    w.mouseMoveEvent({
        {start.x(), 80},
        MouseButton::None,
        0
    });

    w.mouseReleaseEvent({
        {start.x(), 80},
        MouseButton::Left,
        0
    });

    if (view.firstRow() != 98 || view.currentIndex().isValid())
    {
        return 5;
    }

    w.wheelEvent({
        {10, 10},
        MouseButton::None,
        120
    });

    if (bar.value() != 97)
    {
        return 6;
    }

    view.setFirstRow(200);
    if (view.firstRow() != 98 || view.indexAt({20, 37}) != model->index(99)
        || view.visualRect(model->index(98)) != Rect(0, 0, width, 36))
    {
        return 1;
    }

    w.show();
    app.eventLoop().processEvents();
    compact.metrics.minimumHeight = 18;
    compact.metrics.indicatorSize = 12;
    view.setStyle(&compact);
    if (bar.pageSize() != 4 || view.firstRow() != 96 || bar.geometry() != Rect(89, 0, 12, 72))
    {
        return 7;
    }

    view.resize({101, 1800});
    if (bar.isVisible() || view.firstRow() != 0 || view.visualRect(model->index(0)).width() != 101)
    {
        return 8;
    }

    view.resize({101, 72});
    model->clear();
    if (bar.isVisible() || view.firstRow() != 0 || view.indexAt({2, 2}).isValid())
    {
        return 2;
    }

    view.setModel(nullptr);
    model->appendRow({"A"});
    return view.rowCount() == 0 ? 0 : 3;
}

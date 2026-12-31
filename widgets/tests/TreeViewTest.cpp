#include <qotik/core/Application.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/TreeView.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Probe : TreeView
{
    using TreeView::keyPressEvent;
    using TreeView::mousePressEvent;
    using TreeView::TreeView;
};

int main()
{
    Application app;
    auto        model = std::make_shared<StringModel>();
    auto        a     = model->appendRow({"A"});
    auto        b     = model->appendRow({"B"}, a);
    auto        c     = model->appendRow({"C"}, b);
    model->appendRow({"D"});
    WidgetWindow w;
    Probe        v(&w.root());
    v.resize({160, 72});
    v.setModel(model);
    if (v.rowCount() != 2 || v.setCurrentIndex(c))
    {
        return 1;
    }

    v.mousePressEvent({
        {10, 18},
        MouseButton::Left,
        0,
        Widget::Body
    });

    if (!v.verticalBar().isVisible() || v.rowCount() != 3 || v.indexAt({30, 40}) != b)
    {
        return 2;
    }

    v.keyPressEvent({KeyEvent::Right, false, false, false, false});
    v.keyPressEvent({KeyEvent::Right, false, false, false, false});
    if (!v.isExpanded(b) || !v.setCurrentIndex(c))
    {
        return 3;
    }

    w.show();
    app.eventLoop().processEvents();
    v.setExpanded(a, false);
    if (v.verticalBar().isVisible() || v.firstRow() != 0 || v.currentIndex() != a || v.rowCount() != 2)
    {
        return 4;
    }

    v.setExpanded(a, true);
    model->appendRow({"E"}, b);
    if (v.rowCount() != 5)
    {
        return 5;
    }

    model->clear();
    return v.rowCount() == 0 && !v.isExpanded(a) ? 0 : 6;
}

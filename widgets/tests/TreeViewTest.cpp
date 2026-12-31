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

struct CountingModel : StringModel
{
    mutable int queries = 0;

    ModelIndex index(int row, int column = 0, ModelIndex parent = {}) const override
    {
        ++queries;
        return StringModel::index(row, column, parent);
    }
};

bool checkInsertions(Widget& root)
{
    auto model = std::make_shared<CountingModel>();
    auto ready = std::make_shared<CountingModel>();
    ready->appendRows(std::vector<std::vector<std::string>>(2048, {"data"}));
    Probe attached(&root);
    attached.setModel(ready);
    if (ready->queries != 2048 || attached.rowCount() != 2048 || !attached.setCurrentIndex(ready->index(2047)))
    {
        return false;
    }

    Probe view(&root);
    view.resize({200, 120});
    view.setModel(model);
    const auto first = model->appendRow({"root"});
    if (!view.edit(first) || !view.editor())
    {
        return false;
    }

    view.editor()->setText("uncommitted");
    model->queries = 0;
    for (int i = 0; i < 1024; ++i)
    {
        model->appendRow({"next"});
    }

    if (model->queries != 1024 || view.rowCount() != 1025 || view.editor() || model->data(first) != "root"
        || view.currentIndex() != first)
    {
        return false;
    }

    model->queries   = 0;
    const auto child = model->appendRows({{"child"}, {"sibling"}}, first);
    if (model->queries || view.rowCount() != 1025 || view.setCurrentIndex(child))
    {
        return false;
    }

    model->queries  = 0;
    const auto tail = model->appendRows({{"one"}, {"two"}, {"three"}});
    if (model->queries != 3 || view.rowCount() != 1028 || !view.setCurrentIndex(tail))
    {
        return false;
    }

    view.setExpanded(first, true);
    if (!view.setCurrentIndex(child) || view.rowCount() != 1030)
    {
        return false;
    }

    model->appendRows({{"more"}, {"children"}}, first);
    if (view.rowCount() != 1032 || !view.isExpanded(first) || view.currentIndex() != child)
    {
        return false;
    }

    view.setExpanded(first, false);
    if (view.rowCount() != 1028 || view.currentIndex() != first || view.setCurrentIndex(child))
    {
        return false;
    }

    model->queries  = 0;
    const auto last = model->appendRow({"last"});
    return model->queries == 1 && view.rowCount() == 1029 && view.setCurrentIndex(last);
}

int main()
{
    Application  app;
    auto         model = std::make_shared<StringModel>();
    auto         a     = model->appendRow({"A"});
    auto         b     = model->appendRow({"B"}, a);
    auto         c     = model->appendRow({"C"}, b);
    const auto   d     = model->appendRow({"D"});
    WidgetWindow w;
    Probe        v(&w.root());
    v.resize({160, 72});
    v.setModel(model);
    if (v.rowCount() != 2 || v.setCurrentIndex(c) || !v.setCurrentIndex(d) || !v.setCurrentIndex(a))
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
    if (v.rowCount() != 5 || !v.setCurrentIndex(d) || v.currentIndex() != d)
    {
        return 5;
    }

    model->clear();
    if (v.rowCount() || v.isExpanded(a))
    {
        return 6;
    }

    return checkInsertions(w.root()) ? 0 : 7;
}

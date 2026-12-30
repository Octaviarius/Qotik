#include <qotik/core/Application.h>
#include <qotik/widgets/ItemView.h>
#include <qotik/widgets/StringModel.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::textInputEvent;
};

struct Custom : ItemDelegate
{
    mutable std::string last;
    void                paint(Painter&, Rect, const Style&, States, ModelIndex index) const override
    {
        last = index.model->data(index);
    }
};

int main()
{
    Application app;
    Host        w;
    ItemView    v(&w.root()), other(&w.root());
    v.resize({160, 72});
    other.setGeometry({170, 0, 160, 72});
    auto model = std::make_shared<StringModel>();
    auto a     = model->appendRow({"A"});
    v.setModel(model);
    other.setModel(model);
    auto policy = std::make_shared<Custom>();
    other.setDelegate(policy);
    w.show();
    app.eventLoop().processEvents();
    if (!v.edit(a) || !v.editor())
    {
        return 1;
    }

    w.textInputEvent("B");
    w.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    app.eventLoop().processEvents();
    if (model->data(a) != "B" || v.editor() || policy->last != "B")
    {
        return 2;
    }

    v.edit(a);
    w.textInputEvent("C");
    w.keyPressEvent({KeyEvent::Escape, false, false, false, false});
    return model->data(a) == "B" && !v.editor() ? 0 : 3;
}

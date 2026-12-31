#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Probe : Widget
{
    using Widget::Widget;
    enum : PartId
    {
        Handle = Body + 1
    };

    mutable int calls = 0;
    PartId      hitTest(Point p) const override
    {
        ++calls;
        return p.x() > 10 ? PartId(Handle) : PartId(None);
    }
};

int main()
{
    Application  app;
    WidgetWindow w;
    Widget       back(&w.root());
    Probe        front(&w.root());
    back.setGeometry({0, 0, 100, 100});
    front.setGeometry({20, 20, 40, 40});
    const auto hit = w.widgetAt({45, 35});
    if (hit.widget != &front || hit.part != Probe::Handle || front.calls != 1)
    {
        return 1;
    }

    if (w.widgetAt({21, 21}).widget != &back)
    {
        return 2;
    }

    back.raise();
    if (w.widgetAt({45, 35}).widget != &back || front.calls != 2)
    {
        return 3;
    }

    back.setEnabled(false);
    if (w.widgetAt({45, 35}).widget != &front)
    {
        return 4;
    }

    Widget parent(&w.root());
    parent.setGeometry({10, 10, 40, 40});
    Probe nested(&parent);
    nested.setGeometry({-5, 10, 60, 10});
    const auto nestedHit = w.widgetAt({49, 29});
    if (nestedHit.widget != &nested || nestedHit.part != Probe::Handle || nested.calls != 1)
    {
        return 6;
    }

    if (w.widgetAt({50, 29}).widget == &nested || w.widgetAt({49, 30}).widget == &nested || nested.calls != 1)
    {
        return 7;
    }

    parent.setVisible(false);
    if (w.widgetAt({49, 29}).widget == &nested || nested.calls != 1)
    {
        return 8;
    }

    return w.widgetAt({-1, -1}).widget ? 5 : 0;
}

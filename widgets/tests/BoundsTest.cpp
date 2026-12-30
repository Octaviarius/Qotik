#include <qotik/core/Application.h>
#include <qotik/widgets/Widget.h>

using namespace qotik;

struct Probe : Widget
{
    using Widget::Widget;
    int  count = 0;
    void resizeEvent(const ResizeEvent&) override
    {
        ++count;
    }
};

int main()
{
    Application app;
    Widget      root;
    root.move({-10, 15});
    Widget parent(&root);
    parent.move({20, 25});
    Probe w(&parent);
    w.setGeometry({2, 3, 80, 40});
    w.move({4, 6});
    w.resize({80, 40});
    Point p(3, 5);
    if (w.count != 1 || w.rect() != Rect(0, 0, 80, 40) || w.mapToWindow(p) != Point(17, 51))
    {
        return 1;
    }

    return w.mapFromWindow(w.mapToWindow(p)) == p ? 0 : 2;
}

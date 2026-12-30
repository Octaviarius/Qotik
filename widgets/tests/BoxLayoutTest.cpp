#include <qotik/core/Application.h>
#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Widget.h>

using namespace qotik;

int main()
{
    Application app;
    Widget      root, a(&root), b(&root), c(&root);
    SizePolicy  p;
    p.minimum = {10, 10};
    a.setSizePolicy(p);
    p.horizontal = Policy::Expanding;
    p.maximum    = {40, 100};
    b.setSizePolicy(p);
    p.maximum = {200, 100};
    c.setSizePolicy(p);
    root.setLayout<BoxLayout>(Orientation::Horizontal, 5);
    root.resize({120, 50});
    root.activateLayout();
    if (a.size().width() != 10 || b.size().width() != 40 || c.geometry() != Rect(60, 0, 60, 50))
    {
        return 1;
    }

    b.setVisible(false);
    root.activateLayout();
    if (c.geometry() != Rect(15, 0, 105, 50))
    {
        return 2;
    }

    root.setLayout<BoxLayout>(Orientation::Vertical, 2);
    root.activateLayout();
    return c.geometry() == Rect(0, 26, 120, 24) && root.sizeHint() == Size(10, 22) ? 0 : 3;
}

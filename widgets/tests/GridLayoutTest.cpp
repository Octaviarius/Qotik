#include <qotik/core/Application.h>
#include <qotik/widgets/GridLayout.h>
#include <qotik/widgets/Widget.h>

using namespace qotik;
#include <stdexcept>
int main()
{
    Application app;
    Widget      w, a(&w), b(&w), c(&w);
    w.resize({104, 64});
    w.setLayout<GridLayout>(2, 4);
    w.activateLayout();
    if (a.geometry() != Rect(0, 0, 50, 30) || b.geometry() != Rect(54, 0, 50, 30)
        || c.geometry() != Rect(0, 34, 50, 30))
    {
        return 1;
    }

    a.setVisible(false);
    w.activateLayout();
    if (c.geometry() != Rect(54, 0, 50, 64))
    {
        return 2;
    }

    try
    {
        w.setLayout<GridLayout>(0);
        return 3;
    }
    catch (const std::invalid_argument&)
    {
    }

    return 0;
}

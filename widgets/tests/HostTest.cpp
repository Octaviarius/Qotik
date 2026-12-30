#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
#include <stdexcept>

int main()
{
    Application  app;
    WidgetWindow w;
    Widget       child(&w.root());
    Widget       grand(&child);
    w.resize(450, 240);
    if (grand.window() != &w || w.root().rect() != w.rect())
    {
        return 1;
    }

    child.setParent(nullptr);
    if (grand.window())
    {
        return 2;
    }

    try
    {
        w.root().setParent(&grand);
        return 3;
    }
    catch (const std::invalid_argument&)
    {
    }

    return w.root().window() == &w ? 0 : 4;
}

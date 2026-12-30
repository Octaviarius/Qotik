#include <qotik/core/Application.h>
#include <qotik/widgets/Widget.h>

using namespace qotik;
#include <stdexcept>
int main()
{
    Application app;
    Widget      w;
    SizePolicy  s;
    s.minimum    = {10, 20};
    s.maximum    = {60, 70};
    s.horizontal = Policy::Expanding;
    w.setSizePolicy(s);
    if (w.preferredSize() != s.minimum || w.sizePolicy().bounded({100, 12}) != Size(60, 20))
    {
        return 1;
    }

    s.maximum = {0, 0};
    try
    {
        w.setSizePolicy(s);
        return 2;
    }
    catch (const std::invalid_argument&)
    {
    }

    return w.preferredSize() == Size(10, 20) ? 0 : 3;
}

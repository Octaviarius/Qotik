#include <qotik/core/Application.h>
#include <qotik/gui/PainterPath.h>
using namespace qotik;

int main()
{
    Application app;
    PainterPath p;
    p.moveTo(20, 0);
    p.lineTo(120, 0);
    p.lineTo(100, 50);
    p.lineTo(0, 50);
    p.closeSubpath();
    if (!p.contains({30, 20}) || p.contains({2, 3}))
    {
        return 1;
    }

    auto copy = p;
    copy.arcTo({40, 10, 30, 30}, 0, -360);
    copy.closeSubpath();
    if (copy.contains({55, 25}) || !p.contains({55, 25}))
    {
        return 2;
    }

    p.clear();
    p.arcTo({0, 0, 100, 100}, 0, 180);
    if (!p.contains({50, 25}) || p.contains({50, 75}))
    {
        return 3;
    }

    p.clear();
    p.moveTo(0, 50);
    p.quadTo({50, -30}, {100, 50});
    p.cubicTo({100, 100}, {0, 100}, {0, 50});
    p.closeSubpath();
    return p.contains({50, 50}) && !p.contains({5, 5}) ? 0 : 4;
}

#include <qotik/core/Application.h>
#include <qotik/gui/Transform.h>

using namespace qotik;

int main()
{
    Application app;
    Transform   t;
    t.translate(10, 20);
    t.scale(2, 3);
    t.shear(1, 0);
    if (t.map({3, 2}) != PointF(20, 26) || t.mapRect({0, 0, 2, 2}) != RectF(10, 20, 8, 6))
    {
        return 1;
    }

    t.rotate(90);
    auto v = t.map({2, 0});
    if (std::abs(v.x() - 14) > .001f || std::abs(t.inverted().map(v).x() - 2) > .001f)
    {
        return 2;
    }

    t.scale(0, 1);
    try
    {
        t.inverted();
        return 3;
    }
    catch (const std::domain_error&)
    {
    }

    return 0;
}

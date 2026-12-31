#include <qotik/core/Application.h>
#include <qotik/gui/Shape.h>

using namespace qotik;

int main()
{
    Application app;
    const RectF r(2, 3, 80, 40);
    const auto  rect = Shape::rectangle({60, 20, 20, 20});
    const auto  c    = rect.radii(r);
    if (c.topLeft != 30 || c.bottomRight != 10 || rect.contains(r, {3, 4}) || !rect.contains(r, r.center()))
    {
        return 1;
    }

    for (const auto shape : {rect,
                             Shape::capsule(),
                             Shape::ellipse(),
                             Shape::slanted(15, 8),
                             Shape::slanted(-15, 8),
                             Shape::slanted(0, 200)})
    {
        const auto path = shape.outline(r);
        if (!path.contains(r.center()) || path.contains({2.5f, 3.5f}) || !shape.contains(r, r.center())
            || shape.contains({}, {}))
        {
            return 2;
        }

        if (!Shape::path(path).contains(r, r.center()))
        {
            return 3;
        }
    }

    if (!Shape::slanted(81).outline(r).isEmpty() || Shape::rectangle(-2).radii(r).topLeft != 0)
    {
        return 4;
    }

    if (!Shape::slanted(15, 8).contains(r, {8, 36}) || Shape::slanted(-15, 8).contains(r, {8, 36}))
    {
        return 5;
    }

    const auto rounded = Shape::rectangle({10, 0, 0, 0});
    auto       copy    = rounded.outline(r);
    copy.moveTo(100, 100);
    copy.lineTo(120, 100);
    copy.lineTo(120, 120);
    copy.closeSubpath();
    if (!copy.contains({115, 105}) || rounded.outline(r).contains({115, 105}) || rounded.outline(r).contains({3, 4})
        || !Shape::rectangle({0, 10, 0, 0}).outline(r).contains({3, 4}))
    {
        return 6;
    }

    const auto held = rounded.outline(r);
    for (int i = 0; i < 64; ++i)
    {
        const RectF area(static_cast<float>(100 + i), 100, 60, 35);
        if (!rounded.outline(area).contains(area.center()) || rounded.outline(area).contains(r.center()))
        {
            return 7;
        }
    }

    if (!held.contains(r.center()) || !rounded.outline(r).contains(r.center()))
    {
        return 8;
    }
}

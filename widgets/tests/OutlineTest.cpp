#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/Style.h>

using namespace qotik;

struct Half : CommonStyle
{
    mutable PainterPath path;
    Shape               shape(Primitive element, Rect bounds) const override
    {
        bounds.setWidth(bounds.width() / 2);
        path = Style::shape(element, bounds).outline(RectF(bounds));
        return Shape::path(path);
    }
};

int main()
{
    Application app;
    CommonStyle style;
    Rect        r(10, 20, 80, 40);
    const auto  button = Primitive::Button;
    if (style.contains(button, r, {10, 20}) || !style.contains(button, r, r.center()))
    {
        return 1;
    }

    style.metrics.radius = 0;
    if (!style.contains(button, r, {10, 20}) || style.contains(button, r, {90, 20}))
    {
        return 2;
    }

    if (!style.outline(button, {}).isEmpty())
    {
        return 3;
    }

    Half custom;
    return custom.contains(button, r, {15, 30}) && !custom.contains(button, r, {80, 30}) ? 0 : 4;
}

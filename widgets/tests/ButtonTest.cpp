#include <qotik/core/Application.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    void click(Point p)
    {
        mousePressEvent({p, MouseButton::Left, 0});
        mouseReleaseEvent({p, MouseButton::Left, 0});
    }
};

struct Slope : CommonStyle
{
    mutable bool painted = false;
    Shape        shape(Primitive element, Rect r) const override
    {
        return element == Primitive::Button ? Shape::slanted(20) : Style::shape(element, r);
    }

    void drawControl(Painter& p, Control control, const StyleOption& option) const override
    {
        painted = control == Control::Button && styleOptionCast<ButtonOption>(option);
        CommonStyle::drawControl(p, control, option);
    }
};

int main()
{
    Application app;
    Slope       slope;
    CommonStyle straight;
    straight.metrics.radius = 0;
    Host   w;
    Button button(&w.root());
    button.setText("Confirm");
    button.resize({140, 48});
    if (button.sizeHint().height() < straight.metrics.minimumHeight)
    {
        return 1;
    }

    int clicks = 0;
    button.clicked.connect([&] { ++clicks; });
    w.root().setStyle(&slope);
    w.show();
    app.eventLoop().processEvents();
    w.click({2, 2});
    w.click({65, 24});
    if (clicks != 1 || !slope.painted)
    {
        return 2;
    }

    w.root().setStyle(&straight);
    w.click({2, 2});
    return clicks == 2 ? 0 : 3;
}

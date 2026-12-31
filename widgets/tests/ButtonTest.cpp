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
    PainterPath  outline(Primitive element, Rect r) const override
    {
        if (element != Primitive::Button)
        {
            return Style::outline(element, r);
        }

        const RectF bounds(r);
        PainterPath path;
        path.moveTo(20, 0);
        path.lineTo(bounds.right(), 0);
        path.lineTo(bounds.right() - 20, bounds.bottom());
        path.lineTo(0, bounds.bottom());
        path.closeSubpath();
        return path;
    }

    void drawButton(Painter& p, Rect r, States flags) const override
    {
        painted = true;
        Style::drawButton(p, r, flags);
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

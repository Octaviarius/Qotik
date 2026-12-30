#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

#include <qotik/gui/Painter.h>

struct Probe : Widget
{
    using Widget::Widget;
    int  count = 0;
    bool valid = false;

    void paintEvent(Painter& p) override
    {
        ++count;
        valid = p.pen().color() == Color::Black;
        p.setPen(Color::Blue);
        p.drawRect(rect());
    }
};

int main()
{
    Application  app;
    WidgetWindow w;
    Probe        a(&w.root()), b(&a), hidden(&a);
    a.resize({80, 80});
    b.resize({30, 30});
    hidden.resize({30, 30});
    hidden.setVisible(false);
    w.show();
    app.eventLoop().processEvents();
    return a.count > 0 && a.count == b.count && !hidden.count && b.valid ? 0 : 1;
}

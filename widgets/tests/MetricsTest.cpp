#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Probe : Widget
{
    using Widget::Widget;
    Size sizeHint() const override
    {
        return {80, style().metrics.minimumHeight};
    }
};

struct Host : WidgetWindow
{
    int  layouts = 0;
    void layoutWidgets() override
    {
        ++layouts;
    }
};

int main()
{
    Application app;
    CommonStyle large;
    large.metrics.minimumHeight = 72;
    Host  w;
    Probe child(&w.root());
    w.show();
    app.eventLoop().processEvents();
    const int initial = w.layouts;
    w.root().setStyle(&large);
    child.updateGeometry();
    if (child.sizeHint().height() != 72)
    {
        return 1;
    }

    app.eventLoop().processEvents();
    return w.layouts == initial + 1 ? 0 : 2;
}

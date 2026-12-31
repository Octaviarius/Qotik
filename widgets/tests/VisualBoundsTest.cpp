#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Wide : CommonStyle
{
    int           margin = 6;
    mutable RectF clip;
    Rect          visualBounds(Control, const StyleOption& option) const override
    {
        return option.rect.adjusted(-margin, -margin, margin, margin);
    }

    void drawControl(Painter& p, Control id, const StyleOption& option) const override
    {
        clip = p.clipRect();
        p.fillRect(visualBounds(id, option), Color::Red);
        CommonStyle::drawControl(p, id, option);
    }
};

struct Parent : Widget
{
    using Widget::Widget;
    RectF clip;
    void  paintEvent(Painter& p) override
    {
        clip = p.clipRect();
    }
};

int main()
{
    Application  app;
    Wide         style;
    WidgetWindow host;
    Parent       parent(&host.root());
    parent.setGeometry({20, 20, 110, 80});
    Button button(&parent);
    button.setStyle(&style);
    button.setGeometry({3, 12, 80, 40});
    Parent child(&button);
    child.setGeometry({-5, 0, 5, 20});
    host.show();
    auto pump = [&] { app.eventLoop().processEvents(); };
    pump();
    pump();
    if (!child.clip.isEmpty() || style.clip != RectF(-3, -6, 89, 52) || host.widgetAt({22, 40}).widget == &button
        || host.widgetAt({45, 40}).widget != &button)
    {
        return 1;
    }

    style.clip = {};
    button.update({-3, 0, 3, 20});
    pump();
    if (style.clip != RectF(-3, 0, 3, 20))
    {
        return 2;
    }

    style.margin = 0;
    button.update();
    pump();
    if (parent.clip != RectF(0, 6, 89, 52) || style.clip != RectF(0, 0, 80, 40))
    {
        return 3;
    }

    style.margin = 6;
    button.update();
    pump();
    button.setVisible(false);
    pump();
    if (parent.clip != RectF(0, 6, 89, 52))
    {
        return 4;
    }

    button.setVisible(true);
    pump();
    button.move({20, 12});
    pump();
    if (parent.clip != RectF(0, 6, 106, 52))
    {
        return 5;
    }
}

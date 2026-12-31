#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Probe : CommonStyle
{
    mutable std::string last;
    mutable bool        center = false;

    void drawPrimitive(Painter& p, Primitive element, const StyleOption& option) const override
    {
        if (const auto* label = styleOptionCast<TextOption>(option))
        {
            last   = *label->text;
            center = label->alignment == Alignment::Center;
        }

        CommonStyle::drawPrimitive(p, element, option);
    }
};

int main()
{
    Application  app;
    Probe        style;
    WidgetWindow host;
    host.root().setStyle(&style);
    Label l(&host.root());
    l.setText("Text");
    const Size small = l.sizeHint();
    l.resize({250, 40});
    host.show();
    app.eventLoop().processEvents();
    l.text = "Extended text";
    l.setAlignment(Alignment::Center);
    app.eventLoop().processEvents();
    return style.last == "Extended text" && style.center && l.sizeHint().width() > small.width() ? 0 : 1;
}

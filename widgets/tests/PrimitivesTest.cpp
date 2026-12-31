#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Probe : Widget
{
    using Widget::Widget;
    bool painted = false;
    void paintEvent(Painter& p) override
    {
        painted = true;
        for (const auto& key : StyleRegistry::names())
        {
            auto        instance = StyleRegistry::create(key);
            const auto& s        = *instance;
            const auto  flags    = states() | State::Focused | State::Checked;
            const Rect  r(3, 3, 36, 36);
            p.setPen(Color::Green);
            const auto clip = p.clipRect();

            StyleOption option;
            initStyleOption(option);
            option.palette = &s.defaultPalette();
            option.states  = flags;
            s.drawPrimitive(p, Primitive::Panel, option);
            option.rect = r;
            for (auto id : {Primitive::Button,
                            Primitive::Track,
                            Primitive::Progress,
                            Primitive::Handle,
                            Primitive::Field,
                            Primitive::Indicator,
                            Primitive::Separator,
                            Primitive::Focus})
            {
                s.drawPrimitive(p, id, option);
            }

            TextOption        label(option);
            const std::string text = "A";
            label.text             = &text;
            s.drawPrimitive(p, Primitive::Text, label);
            MarkOption mark(option);
            mark.indicator = IndicatorType::Radio;
            s.drawPrimitive(p, Primitive::Indicator, mark);
            s.drawPrimitive(p, Primitive::Arrow, mark);
            option.states = flags | State::Pressed;
            s.drawPrimitive(p, Primitive::Button, option);
            option.states = {};
            s.drawPrimitive(p, Primitive::Button, option);
            s.drawPrimitive(p, Primitive::Indicator, option);
            option.rect = {1, 1, 1, 1};
            s.drawPrimitive(p, Primitive::Button, option);
            mark.element = Primitive::Button;
            s.drawPrimitive(p, Primitive::Focus, mark);
            painted = painted && p.pen().color() == Color::Green && p.clipRect() == clip;
        }
    }
};

int main()
{
    Application  app;
    WidgetWindow window;
    Probe        probe(&window.root());
    probe.resize({160, 100});
    window.show();
    app.eventLoop().processEvents();
    return probe.painted ? 0 : 1;
}

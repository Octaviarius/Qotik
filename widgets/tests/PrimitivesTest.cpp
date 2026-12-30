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
            s.drawPanel(p, rect(), flags);
            s.drawButton(p, r, flags);
            s.drawTrack(p, r, flags);
            s.drawProgress(p, r, flags);
            s.drawHandle(p, r, flags);
            s.drawField(p, r, flags);
            s.drawText(p, r, flags, "A");
            s.drawIndicator(p, r, flags);
            s.drawIndicator(p, r, flags, IndicatorType::Radio);
            s.drawArrow(p, r, flags, Direction::Down);
            s.drawSeparator(p, r, flags);
            s.drawFocus(p, r, flags);
            s.drawButton(p, r, flags | State::Pressed);
            s.drawButton(p, r, {});
            s.drawButton(p, {1, 1, 1, 1}, flags);
            s.drawIndicator(p, r, States());
            s.drawFocus(p, r, flags, Primitive::Button);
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

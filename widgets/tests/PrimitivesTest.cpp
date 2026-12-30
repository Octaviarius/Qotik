#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

#include <qotik/gui/Painter.h>

struct Probe : Widget
{
    using Widget::Widget;
    bool painted = false;
    void paintEvent(Painter& p) override
    {
        const auto& s     = style();
        const auto  flags = states() | State::Focused | State::Checked;
        const Rect  r(3, 3, 36, 36);
        p.setPen(Color::Green);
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
        painted = p.pen().color() == Color::Green;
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

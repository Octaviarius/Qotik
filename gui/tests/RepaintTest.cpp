#include <qotik/core/Application.h>
#include <qotik/gui/Window.h>

using namespace qotik;

struct Probe : Window
{
    int  frames = 0;
    Rect damage;
    void paintEvent(const PaintEvent& event) override
    {
        ++frames;
        damage = event.rect;
    }
};

int main()
{
    Application app;
    Probe       w;
    w.show();
    app.eventLoop().processEvents();
    if (!w.frames)
    {
        return 1;
    }

    w.frames = 0;
    w.update({-3, 10, 20, 20});
    w.update({10, 12, 30, 40});
    w.update({0, 0, 0, 0});
    if (w.frames)
    {
        return 2;
    }

    app.eventLoop().processEvents();
    if (w.frames != 1 || w.damage.intersected(Rect(0, 10, 40, 42)) != Rect(0, 10, 40, 42) || w.damage.width() > 42
        || w.damage.height() > 46)
    {
        return 3;
    }

    w.update();
    app.eventLoop().processEvents();
    return w.frames == 2 && w.damage == w.rect() ? 0 : 4;
}

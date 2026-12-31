#include "../src/windows/BackdropRegions.h"

#include <qotik/core/Application.h>
#include <qotik/gui/Box.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Window.h>

using namespace qotik;

namespace
{
bool checkRegions()
{
    const Rect              client(0, 0, 320, 160);
    const Rect              left(10, 20, 30, 20);
    const Rect              right(70, 20, 30, 20);
    const Rect              gap(50, 25, 2, 2);
    detail::BackdropRegions regions;
    regions.add(left);
    regions.add(right);
    if (regions.repaint(gap, client) != gap || regions.repaint({11, 22, 1, 1}, client) != left
        || regions.repaint({72, 22, 1, 1}, client) != right)
    {
        return false;
    }

    regions.add(right);
    regions.add(left);
    regions.add({38, 22, 34, 12});
    if (regions.repaint({12, 24, 1, 1}, client) != left.united(right))
    {
        return false;
    }

    // First test the lower right rectangle, then expand through the top
    // rectangle. The new damage reaches the lower right rectangle as well.
    regions.add({32, 50, 15, 20});
    regions.add({10, 20, 40, 20});
    if (regions.repaint({10, 28, 6, 30}, client) != Rect(10, 20, 40, 50))
    {
        return false;
    }

    for (int i = 0; i < 65; ++i)
    {
        regions.add({4 * i, 0, 2, 4});
    }

    if (regions.repaint({1, 1, 1, 1}, client) != Rect(0, 0, 258, 4))
    {
        return false;
    }

    regions.add(left);
    regions.add({300, 20, 50, 20});
    if (regions.repaint({310, 30, 1, 1}, client) != Rect(300, 20, 20, 20))
    {
        return false;
    }

    const Rect small(12, 24, 1, 1);
    return regions.repaint(client, client) == client && regions.repaint(small, client) == small;
}

struct Host : Window
{
    Rect damage;
    bool left  = true;
    bool right = true;

    void paintEvent(const PaintEvent& event) override
    {
        damage = event.rect;
        Painter painter(*this);
        painter.clear(Color::Blue);
        BoxEffects effects;
        effects.backdropBlur = 6;
        Box panel;
        panel.effects = &effects;
        if (left)
        {
            painter.drawBox({20, 20, 40, 40}, panel);
        }

        if (right)
        {
            painter.drawBox({240, 20, 40, 40}, panel);
        }
    }
};
} // namespace

int main()
{
    Application app;
    if (!checkRegions())
    {
        return 1;
    }

    Host host;
    host.resize(320, 160);
    host.show();
    app.eventLoop().processEvents();
    auto update = [&](int x) {
        host.damage = {};
        host.update({x, 30, 3, 3});
        app.eventLoop().processEvents();
        return host.damage;
    };

    const auto gap = update(130);
    if (!gap.contains({130, 30}) || gap.width() > 8)
    {
        return 2;
    }

    host.left       = false;
    const auto left = update(32);
    if (!left.contains({15, 15}) || !left.contains({64, 64}) || left.contains({250, 30}))
    {
        return 3;
    }

    if (update(32).width() > 8 || !update(250).contains({284, 64}))
    {
        return 4;
    }

    host.right = false;
    host.update();
    app.eventLoop().processEvents();
    if (update(250).width() > 8)
    {
        return 5;
    }

    // The first small paint discovers a sample outside the prior dependency
    // set. Its follow-up must refresh the full source and leave the gap alone.
    host.left = true;
    update(32);
    app.eventLoop().processEvents();
    if (!host.damage.contains({15, 15}) || !host.damage.contains({64, 64}) || host.damage.contains({130, 30}))
    {
        return 6;
    }

    return 0;
}

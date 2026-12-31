#include <qotik/core/Application.h>
#include <qotik/widgets/Button.h>

using namespace qotik;
#include <qotik/gui/Painter.h>
struct Probe : Button
{
    using Button::paintEvent;
};

int main()
{
    Application app;
    Image       red(Size(16, 16)), green(Size(16, 16)), dest(Size(160, 60));
    {
        Painter p(red);
        p.clear(Color::Red);
    }

    {
        Painter p(green);
        p.clear(Color::Green);
    }

    Icon icon;
    icon.add(red);
    icon.add(green, IconMode::Disabled);
    Probe b;
    b.resize(dest.size());
    b.setText("Open");
    const auto plain = b.sizeHint();
    b.setIcon(&icon);
    if (b.sizeHint().width() <= plain.width())
    {
        return 1;
    }

    b.setIcon(&icon, {20, 20}, IconPosition::Top);
    if (b.sizeHint().height() <= plain.height())
    {
        return 2;
    }

    b.setIcon(&icon, {20, 20}, IconPosition::Only);
    {
        Painter p(dest);
        b.paintEvent(p);
    }

    if (dest.pixel({80, 30}) != Color::Red)
    {
        return 3;
    }

    b.setEnabled(false);
    {
        Painter p(dest);
        b.paintEvent(p);
    }

    if (dest.pixel({80, 30}) != Color::Green)
    {
        return 4;
    }

    b.setIcon(nullptr);
    if (b.sizeHint() != plain)
    {
        return 5;
    }
}

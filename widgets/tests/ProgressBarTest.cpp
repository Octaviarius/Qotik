#include <qotik/core/Application.h>
#include <qotik/widgets/ProgressBar.h>

using namespace qotik;

#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
struct Probe : ProgressBar
{
    using ProgressBar::paintEvent;
};

int main()
{
    Application app;
    Probe       bar;
    int         changes = 0;
    bar.valueChanged.connect([&](int) { ++changes; });
    bar.setRange(-10, 10);
    bar.setValue(20);
    bar.setValue(11);
    if (changes != 1 || bar.value() != 10)
    {
        return 1;
    }

    bar.setValue(0);
    bar.resize({100, 12});
    Image image(bar.size());
    {
        Painter p(image);
        bar.paintEvent(p);
    }

    if (image.pixel({20, 6}) != bar.style().palette.accent.normal || image.pixel({80, 6}) != bar.style().palette.track)
    {
        return 2;
    }

    Palette alternate;
    alternate.accent.normal = Color::Red;
    alternate.track         = Color::Green;
    bar.setPalette(&alternate);
    {
        Painter painter(image);
        bar.paintEvent(painter);
    }

    if (image.pixel({20, 6}) != Color::Red || image.pixel({80, 6}) != Color::Green)
    {
        return 4;
    }

    bar.resetPalette();
    bar.setRange(3, 3);
    return changes == 3 && bar.value() == 3 ? 0 : 3;
}

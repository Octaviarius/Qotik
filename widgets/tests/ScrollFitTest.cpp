#include <qotik/core/Application.h>
#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/ScrollArea.h>

using namespace qotik;

int main()
{
    Application app;
    ScrollArea  area;
    area.resize({200, 120});
    area.setAutoFit(true);
    area.content().setLayout<BoxLayout>(Orientation::Vertical, 0);
    Widget     child(&area.content());
    SizePolicy minimum;
    minimum.minimum = {100, 210};
    child.setSizePolicy(minimum);
    area.activateLayout();
    if (!area.verticalBar().isVisible() || area.horizontalBar().isVisible() || area.content().size().width() != 180)
    {
        return 1;
    }

    child.setVisible(false);
    area.activateLayout();
    if (area.verticalBar().isVisible() || area.content().size() != area.size())
    {
        return 2;
    }

    area.setContentSize({300, 300});
    area.activateLayout();
    return !area.autoFit() && area.horizontalBar().isVisible() ? 0 : 3;
}

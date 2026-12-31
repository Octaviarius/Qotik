#include <qotik/core/Application.h>
#include <qotik/widgets/TabBar.h>

using namespace qotik;
struct Tabs : TabBar
{
    using TabBar::keyPressEvent;
    using TabBar::wheelEvent;
};

int main()
{
    Application app;
    Tabs        tabs;
    tabs.resize({301, 32});
    for (const auto* name : {"One", "Two", "Three"})
    {
        tabs.addTab(name);
    }

    for (int x = 0; x < 301; ++x)
    {
        if (!tabs.tabRect(tabs.hitTest({x, 0}) - 1).contains({x, 0}))
        {
            return 1;
        }
    }

    tabs.keyPressEvent({KeyEvent::End, false, false, false, false});
    if (tabs.currentIndex() != 2)
    {
        return 2;
    }

    tabs.resize({78, 28});
    if (tabs.tabRect(2).isEmpty() || tabs.hitTest({1, 1}) != TabBar::Previous || tabs.hitTest({77, 1}) != TabBar::Next)
    {
        return 4;
    }

    tabs.wheelEvent({{}, MouseButton::None, 120, 0});
    if (tabs.currentIndex() != 1 || tabs.hitTest(tabs.tabRect(1).center()) != 2)
    {
        return 5;
    }

    tabs.removeTab(0);
    tabs.removeTab(1);
    tabs.removeTab(0);
    return tabs.currentIndex() == -1 && tabs.hitTest({0, 0}) == Widget::None ? 0 : 3;
}

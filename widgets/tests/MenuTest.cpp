#include <qotik/core/Application.h>
#include <qotik/widgets/Menu.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
};

int main()
{
    Application app;
    Host        host;
    host.resize(300, 220);
    Menu menu(&host.root());
    int  count = 0;
    auto a     = menu.addMenu("Options").addAction("Run");
    a->triggered.connect([&] { ++count; });
    if (!menu.showAt({20, 20, 1, 1}))
    {
        return 1;
    }

    host.keyPressEvent({KeyEvent::Right, false, false, false, false});
    host.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    if (count != 1 || menu.isOpen())
    {
        return 2;
    }

    menu.addAction(a);
    menu.showAt({20, 20, 1, 1});
    host.keyPressEvent({KeyEvent::Down, false, false, false, false});
    host.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    return count == 2 ? 0 : 3;
}

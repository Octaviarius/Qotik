#include <qotik/core/Application.h>
#include <qotik/widgets/MenuBar.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
};

int main()
{
    Application app;
    Host        host;
    MenuBar     bar(&host.root());
    auto&       file = bar.addMenu("File", 'F');
    file.addAction("Open");
    bar.resize({320, 30});
    bar.activateLayout();
    host.keyPressEvent({'F', false, false, false, true});
    if (!file.isOpen())
    {
        return 1;
    }

    host.keyPressEvent({KeyEvent::Escape, false, false, false, false});
    return file.isOpen() ? 2 : 0;
}

#include <qotik/core/Application.h>
#include <qotik/widgets/MainWindow.h>

using namespace qotik;

int main()
{
    Application app;
    MainWindow  host;
    host.resize(600, 400);
    auto  action = host.menuBar().addMenu("File").addAction("Run");
    auto& button = host.toolBar().addAction(action);
    host.statusBar().setText("Ready");
    host.root().activateLayout();
    auto box = host.centralWidget().geometry();
    if (box.isEmpty() || box.y() != host.toolBar().geometry().bottom()
        || box.bottom() != host.statusBar().geometry().top())
    {
        return 1;
    }

    bool called = false;
    action->triggered.connect([&] { called = true; });
    button.click();
    host.toolBar().setVisible(false);
    host.root().activateLayout();
    return called && host.centralWidget().size().height() > box.height() ? 0 : 2;
}

#include <qotik/core/Application.h>
#include <qotik/widgets/StatusBar.h>

using namespace qotik;

int main()
{
    Application app;
    StatusBar   bar;
    bar.setText("Ready");
    bar.showMessage("Saved", 5);
    bar.setText("Done");
    if (bar.text() != "Saved")
    {
        return 1;
    }

    Timer::singleShot(30, app.eventLoop(), [&] { app.quit(bar.text() == "Done" ? 0 : 2); });
    return app.exec();
}

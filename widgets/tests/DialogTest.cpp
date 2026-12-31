#include <qotik/core/Application.h>
#include <qotik/widgets/Dialog.h>

using namespace qotik;

int main()
{
    Application app;
    Window      parent;
    parent.show();
    Dialog dialog;
    int    accepted = 0, canceled = 0;
    dialog.finished.connect([&](bool ok) {
        if (!parent.isBlocked())
        {
            ++(ok ? accepted : canceled);
        }
    });

    if (!dialog.open(parent) || !parent.isBlocked())
    {
        return 1;
    }

    dialog.accept();
    dialog.reject();
    dialog.open(parent);
    dialog.close();
    return !dialog.isVisible() && accepted == 1 && canceled == 1 ? 0 : 2;
}

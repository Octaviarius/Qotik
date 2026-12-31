#include <qotik/core/Application.h>
#include <qotik/widgets/InputDialog.h>

using namespace qotik;
struct Probe : InputDialog
{
    using Dialog::keyPressEvent;
    using WidgetWindow::textInputEvent;
};

int main()
{
    Application app;
    Window      owner;
    owner.show();
    Probe       input;
    std::string value;
    input.finished.connect([&](bool ok) {
        if (ok)
        {
            value = input.text();
        }
    });

    input.open(owner, "Name", "Old");
    input.textInputEvent("New");
    input.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    if (value != "New" || owner.isBlocked())
    {
        return 1;
    }

    input.open(owner, "Name", "Ignore");
    input.keyPressEvent({KeyEvent::Escape, false, false, false, false});
    return value == "New" && !owner.isBlocked() ? 0 : 2;
}

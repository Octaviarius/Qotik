#include <qotik/core/Application.h>
#include <qotik/widgets/CheckBox.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

int main()
{
    Application  app;
    WidgetWindow window;
    CheckBox     box(&window.root());
    box.setText("Toggle");
    box.resize(box.sizeHint());
    int  changes = 0, clicks = 0;
    bool current = false;
    box.toggled.connect([&](bool on) {
        ++changes;
        current = on;
    });

    box.clicked.connect([&] { ++clicks; });
    box.setChecked(true);
    box.checked = true;
    if (!current || changes != 1 || !box.states().testFlag(State::Checked) || clicks)
    {
        return 1;
    }

    window.show();
    app.eventLoop().processEvents();
    box.click();
    if (current || box.isChecked() || changes != 2 || clicks != 1)
    {
        return 2;
    }

    box.setEnabled(false);
    box.click();
    box.toggle();
    return changes == 3 && current && clicks == 1 ? 0 : 3;
}

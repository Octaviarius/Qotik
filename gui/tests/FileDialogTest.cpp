#include <qotik/core/Application.h>
#include <qotik/gui/FileDialog.h>

using namespace qotik;

int main()
{
    Application app;
    Window      parent;
    FileDialog  picker;
    if (picker.open(parent, FileDialog::Mode::Open))
    {
        return 1;
    }

    parent.show();
    return picker.open(parent, FileDialog::Mode::Save, "bad") ? 2 : 0;
}

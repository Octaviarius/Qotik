#include <qotik/core/Application.h>
#include <qotik/widgets/DialogButtonBox.h>

using namespace qotik;

int main()
{
    Application     app;
    DialogButtonBox box;
    using Role   = DialogButtonBox::Role;
    auto& ok     = box.addButton(Role::Accept);
    auto& cancel = box.addButton(Role::Reject);
    box.resize({400, 60});
    box.activateLayout();
    Role result = Role::Apply;
    box.clicked.connect([&](Role role) { result = role; });
    cancel.click();
    if (result != Role::Reject || ok.geometry().right() >= cancel.geometry().x())
    {
        return 1;
    }

    ok.click();
    return result == Role::Accept ? 0 : 2;
}

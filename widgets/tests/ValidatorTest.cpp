#include <qotik/core/Application.h>
#include <qotik/widgets/InputDialog.h>

using namespace qotik;
struct Editor : LineEdit
{
    using LineEdit::keyPressEvent;
};

int main()
{
    Application app;
    Editor      e;
    int         accepted = 0, rejected = 0;
    e.accepted.connect([&]() { ++accepted; });
    e.inputRejected.connect([&]() { ++rejected; });
    e.setValidator([](const std::string& value) { return value.size() >= 3; });
    e.setText("xy");
    e.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    if (!rejected || accepted || e.hasAcceptableInput())
    {
        return 1;
    }

    e.setText("xyz");
    e.submit();
    if (accepted != 1 || rejected != 1)
    {
        return 2;
    }

    InputDialog dialog;
    dialog.field().setValidator([](const std::string&) { return false; });
    return dialog.field().hasAcceptableInput();
}

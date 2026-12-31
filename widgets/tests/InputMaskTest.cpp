#include <qotik/core/Application.h>
#include <qotik/widgets/LineEdit.h>

using namespace qotik;
struct Editor : LineEdit
{
    using LineEdit::textInputEvent;
};

int main()
{
    Application app;
    Editor      e;
    e.setInputMask("AA-000");
    e.textInputEvent("AB");
    e.textInputEvent("x");
    if (e.hasAcceptableInput() || e.text() != "AB")
    {
        return 1;
    }

    e.textInputEvent("123");
    if (!e.hasAcceptableInput() || e.displayText() != "AB-123" || e.text() != "AB123")
    {
        return 2;
    }

    e.selectAll();
    e.textInputEvent("CD-456");
    if (e.text() != "CD456")
    {
        return 3;
    }

    e.setText(u8"\u0416");
    if (e.hasAcceptableInput() || e.displayText() != e.text())
    {
        return 4;
    }

    e.setInputMask("");
    return !e.hasAcceptableInput();
}

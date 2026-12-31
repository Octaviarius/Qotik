#include <qotik/core/Application.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/ToolButton.h>

using namespace qotik;

int main()
{
    Application app;
    Button      b;
    int         count = 0;
    b.toggled.connect([&](bool) { ++count; });
    b.click();
    if (count || b.isChecked())
    {
        return 1;
    }

    b.setCheckable(true);
    b.click();
    if (!b.isChecked() || b.isPressed() || count != 1)
    {
        return 2;
    }

    b.setEnabled(false);
    b.click();
    if (count != 1)
    {
        return 3;
    }

    b.setCheckable(false);
    if (b.isChecked() || count != 2)
    {
        return 4;
    }

    ToolButton tool;
    auto       action = std::make_shared<Action>("A");
    action->setCheckable(true);
    tool.setAction(action);
    tool.click();
    return !action->isChecked() || !tool.isChecked();
}

#include <qotik/core/Application.h>
#include <qotik/widgets/ToolButton.h>

using namespace qotik;

int main()
{
    Application app;
    ToolButton  tool;
    auto        a = std::make_shared<Action>("Play");
    a->setCheckable(true);
    tool.setAction(a);
    tool.click();
    if (!a->isChecked() || !tool.states().testFlag(State::Checked))
    {
        return 1;
    }

    a->setText("Pause");
    if (tool.text.value() != "Pause")
    {
        return 2;
    }

    a->setEnabled(false);
    if (tool.isEnabled())
    {
        return 3;
    }

    tool.setAction(nullptr);
    a->setEnabled(true);
    return tool.isEnabled() ? 4 : 0;
}

#include <qotik/core/Application.h>
#include <qotik/widgets/ActionGroup.h>

using namespace qotik;

int main()
{
    Application app;
    auto        a = std::make_shared<Action>("A"), b = std::make_shared<Action>("B");
    {
        ActionGroup group;
        if (!group.add(a) || !group.add(b) || group.add(a))
        {
            return 1;
        }

        a->trigger();
        b->setChecked(true);
        b->trigger();
        if (a->isChecked() || group.checkedAction() != b.get())
        {
            return 2;
        }

        b->setChecked(false);
        if (group.checkedAction())
        {
            return 3;
        }
    }

    ActionGroup second;
    return second.add(b) ? 0 : 4;
}

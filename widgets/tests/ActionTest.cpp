#include <qotik/core/Application.h>
#include <qotik/widgets/Action.h>

using namespace qotik;

int main()
{
    Application app;
    int         count = 0;
    auto        key   = std::make_shared<Shortcut>('A', true);
    {
        Action a("Select");
        a.setShortcut(key);
        a.triggered.connect([&] { ++count; });
        a.setCheckable(true);
        key->activated();
        if (!a.isChecked() || count != 1)
        {
            return 1;
        }

        a.setEnabled(false);
        a.trigger();
        if (count != 1 || key->enabled)
        {
            return 2;
        }

        a.setCheckable(false);
        if (a.isChecked())
        {
            return 3;
        }
    }

    key->activated();
    return count == 1 ? 0 : 4;
}

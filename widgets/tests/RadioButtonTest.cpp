#include <qotik/core/Application.h>
#include <qotik/widgets/RadioButton.h>

using namespace qotik;

int main()
{
    Application app;
    RadioGroup  group;
    RadioButton a(group);
    a.click();
    a.click();
    if (!a.isChecked() || group.checkedButton() != &a)
    {
        return 1;
    }

    {
        RadioButton b(group);
        b.setChecked(true);
        if (a.isChecked() || !b.isChecked())
        {
            return 2;
        }

        a.setChecked(true);
        if (b.isChecked())
        {
            return 3;
        }

        b.click();
    }

    return group.checkedButton() == nullptr ? 0 : 4;
}

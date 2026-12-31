#include <qotik/core/Application.h>
#include <qotik/gui/Window.h>

using namespace qotik;

int main()
{
    Application app;
    Window      parent, child, second;
    if (child.showModal(parent))
    {
        return 1;
    }

    parent.show();
    if (!child.showModal(parent) || !parent.isBlocked() || second.showModal(parent))
    {
        return 2;
    }

    parent.close();
    if (!parent.isVisible() || !second.showModal(child))
    {
        return 3;
    }

    second.close();
    child.hide();
    if (child.isBlocked() || parent.isBlocked())
    {
        return 4;
    }

    {
        Window transient;
        if (!transient.showModal(parent))
        {
            return 5;
        }
    }

    return parent.isBlocked() ? 6 : 0;
}

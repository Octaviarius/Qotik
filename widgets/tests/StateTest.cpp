#include <qotik/core/Application.h>
#include <qotik/widgets/Widget.h>

using namespace qotik;

int main()
{
    Application app;
    Widget      root;
    Widget      middle(&root);
    Widget      leaf(&middle);
    root.setVisible(false);
    middle.setEnabled(false);
    if (leaf.isVisible() || leaf.isEnabled())
    {
        return 1;
    }

    leaf.setEnabled(false);
    root.setVisible(true);
    middle.setEnabled(true);
    if (!leaf.isVisible() || leaf.isEnabled())
    {
        return 2;
    }

    leaf.setEnabled(true);
    root.setEnabled(false);
    leaf.setParent(nullptr);
    return leaf.isEnabled() && !middle.isEnabled() ? 0 : 3;
}

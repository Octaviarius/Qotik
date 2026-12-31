#include <qotik/core/Application.h>
#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/Spacer.h>
#include <qotik/widgets/StackLayout.h>

using namespace qotik;

int main()
{
    Application app;
    Widget      parent;
    parent.resize({120, 80});
    Widget first(&parent), second(&parent);
    second.setLayout<BoxLayout>(Orientation::Horizontal);
    Spacer child(Size(77, 31), &second);
    second.resize({120, 80});
    StackLayout layout;
    layout.apply(parent);
    if (child.isVisible() || child.isHidden() || second.preferredSize().width() != 77)
    {
        return 4;
    }

    layout.setCurrentIndex(parent, 1);
    if (!child.isVisible() || second.preferredSize().width() != 77)
    {
        return 5;
    }

    child.setVisible(false);
    if (!child.isHidden() || second.preferredSize().width() != 0)
    {
        return 6;
    }

    Widget box;
    Label  a(&box), b(&box);
    b.setText("Longer page");
    box.resize({250, 140});
    StackLayout stack;
    stack.apply(box);
    if (!a.isVisible() || b.isVisible() || stack.sizeHint(box).width() != b.sizeHint().width())
    {
        return 1;
    }

    if (!stack.setCurrentIndex(box, 1) || a.isVisible() || !b.isVisible() || b.geometry() != box.rect())
    {
        return 2;
    }

    return !stack.setCurrentIndex(box, 2) && stack.currentIndex() == 1 ? 0 : 3;
}

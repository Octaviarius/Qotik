#include <qotik/core/Application.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/StackLayout.h>

using namespace qotik;

int main()
{
    Application app;
    Widget      box;
    Label       a(&box), b(&box);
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

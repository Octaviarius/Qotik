#include <qotik/core/Application.h>
#include <qotik/widgets/StackedWidget.h>

using namespace qotik;

int main()
{
    Application   app;
    StackedWidget stack;
    Widget        a, b, c;
    if (stack.currentIndex() != -1 || stack.addPage(a) != 0 || stack.addPage(b) != 1 || stack.addPage(c) != 2)
    {
        return 1;
    }

    stack.resize({300, 160});
    stack.activateLayout();
    stack.setCurrentIndex(1);
    if (a.isVisible() || !b.isVisible() || c.isVisible() || b.size() != stack.size())
    {
        return 2;
    }

    if (stack.takePage(0) != &a || a.parent() || stack.page(stack.currentIndex()) != &b)
    {
        return 3;
    }

    stack.takePage(0);
    if (!c.isVisible())
    {
        return 4;
    }

    stack.takePage(0);
    return stack.currentIndex() == -1 ? 0 : 5;
}

#include <qotik/core/Application.h>
#include <qotik/widgets/Widget.h>

using namespace qotik;

#include <stdexcept>
int destroyed = 0;

struct Probe : Widget
{
    using Widget::Widget;
    ~Probe() override
    {
        ++destroyed;
    }
};

int main()
{
    Application app;
    Widget      a, b;
    Widget*     child = new Probe(&a);
    Widget*     grand = new Probe(child);
    try
    {
        a.setParent(grand);
        return 1;
    }
    catch (const std::invalid_argument&)
    {
    }

    child->setParent(&b);
    if (!a.children().empty() || child->parent() != &b || b.children().size() != 1)
    {
        return 2;
    }

    child->setParent(nullptr);
    delete child;
    return destroyed == 2 && b.children().empty() ? 0 : 3;
}

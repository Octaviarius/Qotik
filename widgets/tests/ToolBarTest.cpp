#include <qotik/core/Application.h>
#include <qotik/widgets/ToolBar.h>

using namespace qotik;

int main()
{
    Application app;
    ToolBar     bar;
    auto        a     = std::make_shared<Action>("Run");
    auto&       first = bar.addAction(a);
    bar.addSeparator();
    auto& last = bar.addAction(a);
    bar.resize(bar.sizeHint());
    bar.activateLayout();
    if (first.geometry().right() >= last.geometry().left())
    {
        return 1;
    }

    a->setEnabled(false);
    return !first.isEnabled() && !last.isEnabled() ? 0 : 2;
}

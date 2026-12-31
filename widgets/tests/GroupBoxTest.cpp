#include <qotik/core/Application.h>
#include <qotik/widgets/GroupBox.h>

using namespace qotik;

int main()
{
    Application app;
    GroupBox    box;
    box.setTitle("Account");
    box.resize({250, 140});
    box.activateLayout();
    const auto top = box.content().geometry().top();
    if (top <= 10 || box.title() != "Account")
    {
        return 1;
    }

    box.setTitle("");
    box.activateLayout();
    return box.content().geometry().top() < top ? 0 : 2;
}

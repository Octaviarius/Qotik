#include <qotik/core/Application.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

int main()
{
    Application app;
    LineEdit    detached;
    detached.setText("unchanged");
    detached.selectAll();
    if (detached.copy() || detached.cut() || detached.paste() || detached.selectedText() != "unchanged")
    {
        return 1;
    }

    WidgetWindow host;
    LineEdit     attached(&host.root());
    attached.setText("test");
    if (attached.copy() || attached.cut())
    {
        return 2;
    }

    attached.setText(std::string("a\0b", 3));
    attached.selectAll();
    return attached.cut() || attached.text().size() != 3;
}

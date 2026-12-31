#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

int main()
{
    Application app;
    CommonStyle global;
    CommonStyle local(global);
    local = global;
    WidgetWindow w;
    Widget       group(&w.root());
    Widget       child(&group);
    const Style* fallback = &child.style();
    Widget::setDefaultStyle(&global);
    if (&child.style() != &global)
    {
        return 1;
    }

    group.setStyle(&local);
    if (&child.style() != &local || &w.root().style() != &global)
    {
        return 2;
    }

    child.setParent(&w.root());
    if (&child.style() != &global)
    {
        return 3;
    }

    group.setStyle(nullptr);
    Widget::setDefaultStyle(nullptr);
    return &group.style() == fallback && &child.style() == fallback ? 0 : 4;
}

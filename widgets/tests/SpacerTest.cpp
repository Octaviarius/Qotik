#include <qotik/core/Application.h>
#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Spacer.h>

using namespace qotik;

int main()
{
    Application app;
    Widget      w;
    Spacer      a(Orientation::Horizontal, 1, &w);
    Spacer      s(Size(10, 0), &w);
    Spacer      b(Orientation::Horizontal, 2, &w);
    w.setLayout<BoxLayout>(Orientation::Horizontal);
    w.resize({100, 30});
    w.activateLayout();
    return a.size().width() == 30 && b.size().width() == 60 && b.geometry().x() == 40 && s.hitTest({}) == Widget::None ?
               0 :
               1;
}

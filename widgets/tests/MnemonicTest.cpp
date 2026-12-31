#include <qotik/core/Application.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
};

int main()
{
    Application app;
    Host        w;
    Button      button(&w.root());
    LineEdit    field(&w.root());
    button.setMnemonic('a');
    field.setMnemonic('N');
    int clicks = 0;
    button.clicked.connect([&] { ++clicks; });
    w.keyPressEvent({'A', false, false, false, true});
    w.keyPressEvent({'A', true, false, false, true});
    button.setVisible(false);
    w.keyPressEvent({'A', false, false, false, true});
    w.keyPressEvent({'N', false, false, false, true});
    return clicks == 1 && field.hasFocus() ? 0 : 1;
}

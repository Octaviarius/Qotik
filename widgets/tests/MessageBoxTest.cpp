#include <qotik/core/Application.h>
#include <qotik/widgets/MessageBox.h>

using namespace qotik;
struct Question : MessageBox
{
    Question()
        : MessageBox(Kind::Question)
    {
    }

    using MessageBox::keyPressEvent;
    using WidgetWindow::keyReleaseEvent;
};

int main()
{
    Application app;
    Window      parent;
    parent.show();
    Question dialog;
    dialog.setText("Continue?");
    bool result = false;
    dialog.finished.connect([&](bool ok) { result = ok; });
    dialog.open(parent);
    dialog.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    dialog.keyReleaseEvent({KeyEvent::Enter, false, false, false, false});
    return result && !parent.isBlocked() ? 0 : 1;
}

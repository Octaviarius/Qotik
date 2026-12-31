#include <qotik/core/Application.h>
#include <qotik/widgets/FormLayout.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/LineEdit.h>

using namespace qotik;

int main()
{
    Application app;
    Widget      box;
    box.setLayout<FormLayout>(6, Margins(4, 4, 4, 4));
    Label    a(&box);
    LineEdit b(&box);
    Label    c(&box);
    LineEdit d(&box);
    Label    note(&box);
    a.setText("ID");
    c.setText("Project name");
    box.resize({390, 200});
    box.activateLayout();
    if (b.geometry().x() != d.geometry().x() || c.geometry().right() + 6 != d.geometry().x())
    {
        return 1;
    }

    return note.size().width() == 382 && b.geometry().x() == 10 + c.sizeHint().width() ? 0 : 2;
}

#include <qotik/core/Application.h>
#include <qotik/widgets/TextModel.h>

using namespace qotik;

int main()
{
    Application app;
    TextModel   model;
    TextCursor  c;
    model.setText("ab");
    c.select(model.text(), 2, 1);
    model.replace(c, u8"\u042f");
    if (!model.undo() || model.text() != "ab" || model.undo())
    {
        return 1;
    }

    if (!model.redo() || model.text() != u8"a\u042f" || model.redo())
    {
        return 2;
    }

    model.undo();
    model.replace(c, "c");
    if (model.canRedo() || model.text() != "ac")
    {
        return 3;
    }

    model.setText("");
    for (int i = 0; i < 130; ++i)
    {
        model.replace(TextCursor(), "x");
    }

    int count = 0;
    while (model.undo())
    {
        ++count;
    }

    return count != 128 || model.text() != "xx";
}

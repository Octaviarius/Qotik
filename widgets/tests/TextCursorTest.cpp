#include <qotik/core/Application.h>
#include <qotik/widgets/TextCursor.h>

using namespace qotik;

int main()
{
    Application       app;
    const std::string text = u8"x\U0001f600\u0416";
    TextCursor        c;
    c.moveTo(text, text.size());
    c.move(text, false, true);
    c.move(text, false, true);
    if (c.position() != 1 || c.end() != 7 || c.start() != 1)
    {
        return 1;
    }

    c.move(text, true);
    if (c.position() != 7 || c.hasSelection())
    {
        return 2;
    }

    try
    {
        c.select(text, 0, 2);
        return 3;
    }
    catch (const std::out_of_range&)
    {
    }

    if (c.anchor() != 7)
    {
        return 4;
    }

    c.moveTo(text, 0);
    c.move(text, false);
    return c.position() != 0;
}

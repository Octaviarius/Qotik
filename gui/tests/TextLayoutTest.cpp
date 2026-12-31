#include <qotik/core/Application.h>
#include <qotik/gui/TextLayout.h>

using namespace qotik;
#include <stdexcept>
int main()
{
    Application       app;
    const Font        font;
    const std::string str = u8"A\U0001f600\nabc";
    TextLayout        layout(str, font);
    const auto        first  = layout.caret(0);
    const auto        second = layout.caret(6);
    if (second.y() <= first.y() || layout.selection(str.size(), 0).size() < 2 || !layout.selection(1, 1).empty())
    {
        return 1;
    }

    if (layout.hitTest({second.x(), second.y() + 1}) != 6 || layout.caret(5).x() <= layout.caret(1).x())
    {
        return 2;
    }

    try
    {
        layout.caret(2);
        return 3;
    }
    catch (const std::out_of_range&)
    {
    }

    TextLayout wrapped("one two three four five", font, TextLayout("one two", font).size().width());
    if (wrapped.size().height() <= first.height() || wrapped.selection(0, 20).size() < 2)
    {
        return 4;
    }

    if (TextLayout("", font).caret(0).height() <= 0 || TextLayout("x\n", font).caret(2).y() <= 0)
    {
        return 5;
    }

    return 0;
}

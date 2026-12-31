#include <qotik/core/Application.h>
#include <qotik/widgets/TextModel.h>

using namespace qotik;

int main()
{
    Application app;
    TextModel   model;
    model.setText(u8"A\u044fB");
    TextCursor c;
    c.select(model.text(), 3, 1);
    int count = 0;
    model.changed.connect([&](std::size_t pos, std::size_t oldSize, std::size_t size) {
        if (pos == 1 && oldSize == 2 && size == 1)
        {
            ++count;
        }
    });

    model.replace(c, "x");
    if (count != 1 || model.text() != "AxB")
    {
        return 1;
    }

    for (const char* bad : {"\n", "\x80", "\xf0\x80\x80\x80", "\xed\xa0\x80", "\xc1\x81", "\xf5\x80\x80\x80", "\xc2"})
    {
        try
        {
            model.setText(bad);
            return 2;
        }
        catch (const std::invalid_argument&)
        {
        }
    }

    TextModel multi(true);
    multi.setText("a\nb");
    return model.text() != "AxB" || !multi.isMultiline();
}

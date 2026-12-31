#include <qotik/core/Application.h>
#include <qotik/widgets/CommonStyle.h>

using namespace qotik;
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
int main()
{
    Application  app;
    CommonStyle  style;
    SliderOption range;
    range.rect  = {10, 20, 120, 20};
    range.value = 50;
    if (styleOptionCast<SliderOption>(range) != &range || styleOptionCast<TextOption>(range)
        || styleOptionCast<MarkOption>(StyleOption()))
    {
        return 1;
    }

    if (style.partRect(Control::Slider, StylePart::Handle, range) != Rect(60, 20, 20, 20)
        || style.hitTest(Control::Slider, {70, 30}, range) != StylePart::Handle
        || style.hitTest(Control::Slider, {16, 30}, range) != StylePart::Track
        || style.hitTest(Control::Slider, {10, 20}, range) != StylePart::None)
    {
        return 2;
    }

    range.page = 100;
    if (style.partRect(Control::ScrollBar, StylePart::Handle, range) != Rect(40, 20, 60, 20))
    {
        return 3;
    }

    Palette local;
    local.accent.normal = Color::Red;
    range.palette       = &local;
    range.states        = State::Enabled;
    Image im(Size(150, 60));
    {
        Painter p(im);
        style.drawControl(p, Control::Button, range);
        style.drawControl(p, Control::CustomBase, range);
        style.drawControl(p, Control::Slider, range);
    }

    if (im.pixel({70, 30}) != Color::Red || im.pixel({15, 22}).alpha())
    {
        return 4;
    }
}

#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>

using namespace qotik;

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
    if (style.partRect(Control::ScrollBar, StylePart::Handle, range) != Rect(50, 20, 40, 20)
        || style.partRect(Control::ScrollBar, StylePart::Track, range) != Rect(30, 20, 80, 20)
        || style.hitTest(Control::ScrollBar, {20, 30}, range) != StylePart::Decrement
        || style.hitTest(Control::ScrollBar, {120, 30}, range) != StylePart::Increment)
    {
        return 3;
    }

    for (int length = 1; length <= 100; ++length)
    {
        SliderOption bar;
        bar.orientation  = Orientation::Vertical;
        bar.rect         = {5, 10, 20, length};
        bar.page         = 200;
        bar.maximum      = 1;
        const auto track = style.partRect(Control::ScrollBar, StylePart::Track, bar);
        const auto up    = style.partRect(Control::ScrollBar, StylePart::Decrement, bar);
        const auto down  = style.partRect(Control::ScrollBar, StylePart::Increment, bar);
        const auto start = style.partRect(Control::ScrollBar, StylePart::Handle, bar);
        bar.value        = 1;
        const auto end   = style.partRect(Control::ScrollBar, StylePart::Handle, bar);
        if (up.bottom() != track.top() || down.top() != track.bottom() || start.top() != track.top()
            || end.bottom() != track.bottom() || start.height() < 1 || (track.height() > 1 && start == end))
        {
            return 5;
        }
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

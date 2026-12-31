#include <algorithm>
#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/StyleRegistry.h>

using namespace qotik;

int main()
{
    Application app;
    const auto  luna = StyleRegistry::create("XP Luna");
    if (!luna || luna->palette.window != Color::fromRgb(0xece9d8)
        || luna->palette.selection != Color::fromRgb(0x316ac5))
    {
        return 6;
    }

    SliderOption range;
    range.rect   = {0, 0, 120, 24};
    range.states = State::Enabled;
    range.value  = 50;
    range.page   = 50;
    Image sample(Size(120, 54));
    {
        Painter p(sample);
        p.clear(Color::Transparent);
        luna->drawControl(p, Control::ScrollBar, range);
        range.rect = {0, 30, 120, 24};
        luna->drawControl(p, Control::ProgressBar, range);
    }

    const Color thumb = sample.pixel({54, 9}), block = sample.pixel({5, 42});
    if (thumb.blue() <= thumb.red() || block.green() <= block.blue() || sample.pixel({5, 30}).alpha())
    {
        return 7;
    }

    std::vector<std::vector<unsigned>> fingerprints;
    for (const auto& name : StyleRegistry::names())
    {
        auto       style = StyleRegistry::create(name);
        TextOption tab;
        tab.rect   = {3, 3, 100, 22};
        tab.states = State::Enabled;
        Image tabs(Size(106, 56));
        {
            Painter p(tabs);
            p.clear(Color::Transparent);
            style->drawControl(p, Control::Tab, tab);
            tab.rect = {3, 31, 100, 22};
            tab.states.setFlag(State::Selected, true);
            style->drawControl(p, Control::Tab, tab);
        }

        bool different = false;
        for (int y = 0; y < 28; ++y)
        {
            for (int x = 0; x < 106; ++x)
            {
                const auto normal   = tabs.pixel({x, y});
                const auto selected = tabs.pixel({x, y + 28});
                if (!tab.rect.contains({x, y + 28}) && (normal.alpha() || selected.alpha()))
                {
                    return 11;
                }

                different = different || normal != selected;
            }
        }

        if (!different)
        {
            return 12;
        }

        if (name == "XP Luna" && tabs.pixel({53, 32}) != Color::fromRgb(0xffc73c))
        {
            return 13;
        }

        if (name == "KDE Breeze" && tabs.pixel({53, 32}) != style->palette.accent.normal)
        {
            return 14;
        }

        for (auto axis : {Orientation::Horizontal, Orientation::Vertical})
        {
            SliderOption scroll;
            scroll.rect        = axis == Orientation::Horizontal ? Rect(5, 11, 190, 17) : Rect(5, 11, 17, 190);
            scroll.orientation = axis;
            scroll.page        = 50;
            scroll.value       = 50;
            scroll.states      = State::Enabled;
            const auto part    = [&](PartId id) { return style->partRect(Control::ScrollBar, id, scroll); };
            const auto track   = part(StylePart::Track);
            for (auto id : {StylePart::Decrement, StylePart::Increment, StylePart::Handle})
            {
                const Rect area = part(id);
                if (area.isEmpty() || style->hitTest(Control::ScrollBar, area.center(), scroll) != id)
                {
                    return 8;
                }

                if (id != StylePart::Handle && !track.intersected(area).isEmpty())
                {
                    return 9;
                }
            }

            scroll.value     = 0;
            const auto start = part(StylePart::Handle);
            scroll.value     = 100;
            const auto end   = part(StylePart::Handle);
            if (start.topLeft() != track.topLeft() || end.bottom() != track.bottom() || end.right() != track.right())
            {
                return 10;
            }
        }

        Image        image(Size(144, 72));
        ButtonOption button;
        button.rect       = {16, 16, 112, 40};
        button.states     = State::Enabled;
        const auto bounds = style->visualBounds(Control::Button, button);
        {
            Painter p(image);
            p.clear(Color::Transparent);
            style->drawControl(p, Control::Button, button);
        }

        if (!image.pixel({72, 36}).alpha())
        {
            return 1;
        }

        std::vector<unsigned> pixels;
        for (int y = 0; y < 72; ++y)
        {
            for (int x = 0; x < 144; ++x)
            {
                auto c = image.pixel({x, y});
                if (c.alpha() && !bounds.contains({x, y}))
                {
                    return 2;
                }

                pixels.push_back(c.rgba());
            }
        }

        if (std::find(fingerprints.begin(), fingerprints.end(), pixels) != fingerprints.end())
        {
            return 3;
        }

        fingerprints.push_back(std::move(pixels));
        if (name == "Neumorphism" || name == "Glassmorphism" || name == "Brutalism")
        {
            button.states.setFlag(State::Pressed, true);
            if (bounds == button.rect || style->visualBounds(Control::Button, button) != button.rect)
            {
                return 4;
            }

            const auto before = image.pixel({72, 19});
            {
                Painter p(image);
                p.clear(Color::Transparent);
                style->drawControl(p, Control::Button, button);
            }

            if (image.pixel({72, 19}) == before || image.pixel({72, 57}).alpha())
            {
                return 5;
            }
        }
    }
}

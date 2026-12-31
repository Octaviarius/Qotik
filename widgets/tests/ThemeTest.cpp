#include <algorithm>
#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/StyleRegistry.h>

using namespace qotik;

namespace
{
bool checkFieldTiles()
{
    auto    style = StyleRegistry::create("Fusion");
    Image   cached(Size(48, 30));
    Image   reference(cached.size());
    Palette palette = style->palette;

    // Match the button's resolved colors to the field's. Only the primitive
    // distinguishes a shaded button from a solid field in the first pair.
    palette.panel = palette.border = palette.field = Color::Black;
    palette.track                                  = Color(80, 160, 90, 130);
    const Color  rim(77, 77, 77);
    const States normal  = State::Enabled;
    const States pressed = normal | State::Pressed;
    struct Sample
    {
        Primitive element;
        States    states;
        Color     rim;
        Color     background;
        float     stroke;
        int       width;
    };

    const Sample cases[] = {
        {Primitive::Button,                  normal,        rim, Color::White, 1, 38},
        { Primitive::Field,                  normal,        rim, Color::White, 1, 38},
        { Primitive::Field,                  normal, Color::Red, Color::White, 1, 38},
        { Primitive::Field,                 pressed, Color::Red, Color::White, 1, 38},
        { Primitive::Field,                 pressed, Color::Red,  Color::Blue, 1, 38},
        { Primitive::Field,                 pressed, Color::Red,  Color::Blue, 2, 38},
        { Primitive::Field,                 pressed, Color::Red,  Color::Blue, 2, 35},
        { Primitive::Field,                  normal, Color::Red,  Color::Blue, 2, 35},
        { Primitive::Field, normal | State::Focused, Color::Red,  Color::Blue, 2, 35},
        { Primitive::Field, normal | State::Hovered, Color::Red,  Color::Blue, 2, 35},
        { Primitive::Field,                  normal,        rim, Color::White, 1, 38}
    };

    for (const auto& sample : cases)
    {
        palette.window             = sample.rim;
        style->metrics.borderWidth = sample.stroke;
        StyleOption option;
        option.rect     = {0, 0, sample.width, 21};
        option.states   = sample.states;
        option.palette  = &palette;
        const auto draw = [&](Painter& p) {
            p.translate(4, 3);
            p.intersectClipRect(option.rect);
            style->drawPrimitive(p, sample.element, option);
        };

        // A new painter has no record of the clear and must use vector drawing.
        {
            Painter p(reference);
            p.clear(sample.background);
        }

        {
            Painter p(reference);
            draw(p);
        }

        // Check admission, initial upload and steady reuse against identical pixels.
        for (int pass = 0; pass < 20; ++pass)
        {
            {
                Painter p(cached);
                p.clear(sample.background);
                draw(p);
            }

            for (int y = 0; y < cached.size().height(); ++y)
            {
                for (int x = 0; x < cached.size().width(); ++x)
                {
                    if (cached.pixel({x, y}) != reference.pixel({x, y}))
                    {
                        return false;
                    }
                }
            }
        }
    }

    return true;
}

bool checkFieldDamage()
{
    auto       style = StyleRegistry::create("Fusion");
    Image      full(Size(64, 40));
    Image      partial(full.size());
    const auto background = Color::fromRgb(0x392574);
    Palette    palette    = style->palette;
    palette.track         = Color(137, 195, 62);

    StyleOption option;
    option.rect    = {0, 0, 8192, 480};
    option.palette = &palette;
    option.states  = State::Enabled;
    for (int i = 0; i < 6; ++i)
    {
        const Rect damage(3, i == 2 ? 0 : 4, 24, 16);
        style->metrics.borderWidth = i == 3 ? 3.f : 1.f;
        option.states.setFlag(State::Pressed, i == 1);
        palette.field = Color(45, 120, 210, i == 5 ? 140 : 255);
        for (auto* image : {&full, &partial})
        {
            Painter p(*image);
            p.clear(background);
            if (image == &partial)
            {
                p.intersectClipRect(damage);
            }

            // The full pass touches the top border, so it uses the original contour.
            p.translate(i == 2 ? 3.f : -640.f, 0);
            if (i == 4)
            {
                p.scale(1.25f, 1.25f);
            }

            style->drawControl(p, Control::TableView, option);
        }

        for (int y = 0; y < partial.size().height(); ++y)
        {
            for (int x = 0; x < partial.size().width(); ++x)
            {
                const Point point(x, y);
                if (partial.pixel(point) != (damage.contains(point) ? full.pixel(point) : background))
                {
                    return false;
                }
            }
        }
    }

    return true;
}
} // namespace

int main()
{
    Application app;
    if (!checkFieldTiles())
    {
        return 16;
    }

    if (!checkFieldDamage())
    {
        return 15;
    }

    const auto luna = StyleRegistry::create("XP Luna");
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
            SliderOption slider;
            slider.orientation    = axis;
            slider.states         = State::Enabled;
            const bool horizontal = axis == Orientation::Horizontal;
            slider.rect           = horizontal ? Rect(5, 5, 190, 36) : Rect(5, 5, 36, 190);
            for (int value : {0, 50, 100})
            {
                slider.value = value;
                const auto r = style->partRect(Control::Slider, StylePart::Handle, slider);
                if (r.isEmpty() || r.intersected(slider.rect) != r
                    || style->hitTest(Control::Slider, r.center(), slider) != StylePart::Handle)
                {
                    return 15;
                }

                if ((value == 0 && (horizontal ? r.left() != slider.rect.left() : r.top() != slider.rect.top()))
                    || (value == 100
                        && (horizontal ? r.right() != slider.rect.right() : r.bottom() != slider.rect.bottom())))
                {
                    return 16;
                }

                if (name == "Classic" || name == "XP Luna" || name == "Aqua")
                {
                    const Point outside(r.right() - 1, r.bottom() - 1);
                    const Point inside = horizontal ? Point(r.center().x(), r.bottom() - 2) :
                                                      Point(r.right() - 2, r.center().y());
                    if (style->hitTest(Control::Slider, outside, slider) == StylePart::Handle
                        || style->hitTest(Control::Slider, inside, slider) != StylePart::Handle)
                    {
                        return 17;
                    }
                }
            }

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

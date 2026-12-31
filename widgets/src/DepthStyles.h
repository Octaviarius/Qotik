#pragma once
#include "Theme.h"
namespace qotik
{
namespace detail
{
    class NeumorphicStyle final : public ThemedStyle
    {
    public:
        NeumorphicStyle()
        {
            neutral        = true;
            metrics.radius = 13;
            palette.window = palette.panel = palette.field = Color::fromRgb(0xe4eaf3);
            palette.text = palette.caret = Color::fromRgb(0x334463);
            palette.track                = Color::fromRgb(0xd0d8e6);
            accent(Color::fromRgb(0x526bd8));
        }

        Shape shape(Primitive key, Rect r) const override
        {
            return key == Primitive::Indicator ? Shape::rectangle(6) : Style::shape(key, r);
        }

        bool decorate(Primitive id, const StyleOption& o, Decoration& surface) const override
        {
            const auto& c             = colors(o);
            const auto  st            = o.states;
            auto&       b             = surface.box;
            // Scale the highlight with the surface so dark palettes keep a soft edge.
            const unsigned brightness = (c.window.red() + 2u * c.window.green() + c.window.blue()) / 4;
            const auto     light      = mix(c.window, Color::White, 8 + brightness * 92 / 255);
            const auto     shade      = mix(c.window, Color::Black, 73);
            switch (id)
            {
                case Primitive::Button:
                {
                    const bool inset = pressed(st);
                    b.background     = st.testFlag(State::Hovered) ? mix(c.panel, c.accent.color(st), 6) : c.panel;
                    if (st.testFlag(State::Enabled))
                    {
                        const float d = inset ? 3.f : 5.f;
                        surface.shadow(alpha(shade, 92), {d, d}, 10, inset);
                        surface.shadow(alpha(light, 230), {-d, -d}, 10, inset);
                    }

                    return true;
                }

                case Primitive::Field:
                case Primitive::Track:
                    b.background = id == Primitive::Field ? c.field : c.track;
                    surface.shadow(alpha(shade, 88), {2, 2}, 6, true);
                    surface.shadow(alpha(light, 215), {-2, -2}, 6, true);
                    return true;
                case Primitive::Indicator:
                case Primitive::Handle:
                    b.background = id == Primitive::Handle || st.testFlag(State::Checked) ? c.accent.color(st) :
                                                                                            c.track;
                    surface.shadow(alpha(shade, 120), {1, 1}, 4, true);
                    surface.shadow(alpha(light, 150), {-1, -1}, 4, true);
                    return true;
                default:
                    return false;
            }
        }
    };

    class GlassStyle final : public ThemedStyle
    {
    public:
        GlassStyle()
        {
            neutral        = true;
            metrics.radius = 12;
            palette.window = Color::fromRgb(0x294282);
            palette.panel  = Color::fromRgb(0x253762);
            palette.field  = Color::fromRgb(0x1d2b56);
            palette.text = palette.caret = Color::White;
            palette.muted                = Color::fromRgb(0xc3d1ef);
            palette.border               = alpha(Color::White, 144);
            palette.track                = alpha(Color::White, 68);
            palette.onAccent = palette.onSelection = palette.field;
            palette.textSelection                  = Color::fromRgb(0x356cb1);
            accent(Color::fromRgb(0x89faff));
        }

        Shape shape(Primitive key, Rect r) const override
        {
            return key == Primitive::Indicator ? Shape::rectangle(6) : Style::shape(key, r);
        }

        bool decorate(Primitive id, const StyleOption& o, Decoration& surface) const override
        {
            const auto& c  = colors(o);
            const auto  st = o.states;
            auto&       b  = surface.box;
            switch (id)
            {
                case Primitive::Button:
                case Primitive::Field:
                case Primitive::Panel:
                {
                    const bool down  = pressed(st);
                    const bool hover = st.testFlag(State::Hovered) && st.testFlag(State::Enabled);
                    const auto glass = alpha(c.text, down ? 18 : hover ? 104 : 62);
                    b.background     = alpha(c.field, down ? 149 : id == Primitive::Field ? 110 : 74);
                    surface.shade(o.rect,
                                  {
                                      {0, glass},
                                      {1, alpha(glass, 12)}
                    });

                    b.border                = Pen(hover ? c.text : c.border, 1);
                    surface.fx.backdropBlur = 12;
                    if (id == Primitive::Button)
                    {
                        surface.shadow(alpha(c.field, 110), {0, 3}, 8, down);
                    }

                    return true;
                }

                case Primitive::Handle:
                    b.background = c.text;
                    b.border     = Pen(c.accent.color(st), 2);
                    return true;
                case Primitive::Indicator:
                    b.background = st.testFlag(State::Checked) ? c.accent.color(st) : alpha(c.panel, 90);
                    b.border     = Pen(c.border, 1);
                    return true;
                default:
                    return false;
            }
        }
    };

} // namespace detail
} // namespace qotik

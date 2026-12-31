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
            raisedTools       = true;
            tabFace           = detail::TabFace::Inset;
            neutral           = true;
            metrics.radius    = 13;
            progressThickness = 10;
            palette.window = palette.panel = palette.field = Color::fromRgb(0xe9ebef);
            palette.text = palette.caret = Color::fromRgb(0x555c69);
            palette.track                = Color::fromRgb(0xd8dce2);
            accent(Color::fromRgb(0x0d4bff));
        }

        Color checkInk(const Palette& c, States st) const override
        {
            return st.testFlag(State::Enabled) ? c.text : c.muted;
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
                    if (surface.embedded && !inset)
                    {
                        surface.shade(o.rect,
                                      {
                                          {0,   light},
                                          {1, c.track}
                        });

                        b.border = Pen(mix(c.track, c.text, 14), 1);
                    }
                    else if (st.testFlag(State::Enabled))
                    {
                        const float d = inset ? 3.f : 4.f;
                        surface.shadow(alpha(shade, 63), {d, d}, 10, inset);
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
                case Primitive::Progress:
                {
                    const auto* range    = styleOptionCast<SliderOption>(o);
                    const auto  start    = c.accent.color(st);
                    const bool  standard = c.accent.normal == palette.accent.normal;
                    const auto  end      = !st.testFlag(State::Enabled) ? start :
                                           standard                     ? Color::fromRgb(0x37ced9) :
                                                                          c.accent.hovered;
                    surface.shade(o.rect,
                                  {
                                      {0, start},
                                      {1,   end}
                    },
                                  !range || range->orientation == Orientation::Horizontal);
                    return true;
                }

                case Primitive::Indicator:
                case Primitive::Handle:
                {
                    const bool inset = id == Primitive::Indicator ? st.testFlag(State::Checked) : pressed(st);
                    b.background     = st.testFlag(State::Hovered) ? mix(c.panel, c.accent.color(st), 8) : c.panel;
                    if (inset)
                    {
                        surface.shadow(alpha(shade, 93), {1, 1}, 4, true);
                        surface.shadow(alpha(light, 215), {-1, -1}, 4, true);
                    }
                    else
                    {
                        surface.shade(o.rect,
                                      {
                                          {0,   light},
                                          {1, c.track}
                        });

                        b.border = Pen(mix(c.track, c.text, 14), 1);
                    }

                    return true;
                }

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
            raisedTools       = true;
            tabFace           = detail::TabFace::Glass;
            neutral           = true;
            metrics.radius    = 14;
            progressThickness = 8;
            palette.window    = Color::fromRgb(0x1052b7);
            palette.panel     = Color::fromRgb(0x175cba);
            palette.field     = Color::fromRgb(0x093980);
            palette.text = palette.caret = Color::White;
            palette.muted                = Color::fromRgb(0xdbefff);
            palette.border               = alpha(Color::White, 62);
            palette.track                = alpha(Color::White, 68);
            palette.onAccent = palette.onSelection = palette.field;
            palette.textSelection                  = Color::fromRgb(0x356cb1);
            accent(Color::fromRgb(0x99f4ff));
            palette.focus = Color::White;
        }

        Shape shape(Primitive key, Rect r) const override
        {
            if (key == Primitive::Button || key == Primitive::Field)
            {
                return Shape::capsule();
            }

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
                    const auto glint = alpha(c.text, down ? 24 : hover ? 116 : 78);
                    b.background     = alpha(c.field, down ? 158 : id == Primitive::Field ? 108 : 54);
                    surface.shade(o.rect,
                                  {
                                      {0, glint},
                                      {1, alpha(c.accent.normal, down ? 20 : 54)}
                    },
                                  true);

                    if (surface.embedded)
                    {
                        b.shape = Shape::rectangle(5);
                    }

                    b.border                = Pen(hover ? c.text : c.border, 1);
                    surface.fx.backdropBlur = 12;
                    if (id == Primitive::Button)
                    {
                        surface.shadow(alpha(c.field, 94), {0, 4}, 10, down);
                    }

                    return true;
                }

                case Primitive::Progress:
                    surface.shade(o.rect,
                                  {
                                      {0,             c.text},
                                      {1, c.accent.color(st)}
                    },
                                  true);
                    return true;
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

#pragma once
#include "Theme.h"
namespace qotik
{
namespace detail
{
    class LunaStyle final : public ThemedStyle
    {
    public:
        LunaStyle()
        {
            neutral               = true;
            metrics.radius        = 3;
            metrics.indicatorSize = 15;
            palette.window = palette.panel = Color::fromRgb(0xece9d8);
            palette.text = palette.caret = Color::Black;
            palette.border               = Color::fromRgb(0x7f9db9);
            palette.track                = Color::fromRgb(0xc9c7ba);
            accent(Color::fromRgb(0x208326));
            palette.selection = Color::fromRgb(0x316ac5);
            palette.focus     = Color::fromRgb(0xf6a12b);
        }

        Shape shape(Primitive key, Rect) const override
        {
            return Shape::rectangle(key == Primitive::Button ? 3.f : key == Primitive::Handle ? 2.f : 0.f);
        }

        void drawControl(Painter& p, Control id, const StyleOption& o) const override
        {
            CommonStyle::drawControl(p, id, o);
            if (id != Control::ProgressBar || o.rect.isEmpty())
            {
                return;
            }

            const auto* range = styleOptionCast<SliderOption>(o);
            if (!range)
            {
                return;
            }

            const auto fill = partRect(id, StylePart::Contents, o);
            const auto gap  = colors(o).track;
            if (range->orientation == Orientation::Horizontal)
            {
                for (int x = fill.x() + 9; x < fill.right(); x += 10)
                {
                    p.fillRect(Rect(x, fill.y(), 1, fill.height()), gap);
                }
            }
            else
            {
                for (int y = fill.y() + 9; y < fill.bottom(); y += 10)
                {
                    p.fillRect(Rect(fill.x(), y, fill.width(), 1), gap);
                }
            }
        }

        Color checkInk(const Palette& c, States st) const override
        {
            return c.accent.color(st);
        }

        bool decorate(Primitive id, const StyleOption& o, Decoration& surface) const override
        {
            const auto& c     = colors(o);
            const auto  st    = o.states;
            auto&       b     = surface.box;
            const auto  light = mix(c.window, c.field, 92);
            const auto  base  = mix(c.window, c.text, 15);
            switch (id)
            {
                case Primitive::Button:
                case Primitive::Handle:
                {
                    const bool down = pressed(st);
                    surface.shade(o.rect,
                                  {
                                      {0, down ? base : light},
                                      {0.7f, down ? light : mix(c.window, light, 52)},
                                      {1, down ? c.window : base}
                    });

                    b.border = Pen(st.testFlag(State::Enabled) ? mix(c.selection, c.text, 45) : c.border, 1);
                    if (id == Primitive::Handle || (st.testFlag(State::Enabled) && st.testFlag(State::Hovered)))
                    {
                        surface.fx.outline.pen    = Pen(id == Primitive::Handle ? c.accent.color(st) : c.focus, 2);
                        surface.fx.outline.offset = -3;
                    }

                    return true;
                }

                case Primitive::Indicator:
                case Primitive::Field:
                    b.background = c.field;
                    b.border     = Pen(c.border, 1);
                    surface.shadow(alpha(c.text, 55), {1, 1}, 3, true);
                    return true;
                case Primitive::Track:
                    b.background = c.track;
                    b.border     = Pen(base, 1);
                    return true;
                case Primitive::Progress:
                {
                    auto green = c.accent.color(st);
                    surface.shade(o.rect,
                                  {
                                      {0, green},
                                      {0.32f, mix(green, c.field, 46)},
                                      {1, green}
                    });

                    return true;
                }

                default:
                    return false;
            }
        }
    };

    class AquaStyle final : public ThemedStyle
    {
    public:
        AquaStyle()
        {
            neutral               = true;
            metrics.radius        = 5;
            metrics.indicatorSize = 18;
            palette.window        = Color::fromRgb(0xf0f0f0);
            palette.text = palette.caret = Color::fromRgb(0x091427);
            palette.border               = Color::fromRgb(0x8793a3);
            palette.track                = Color::fromRgb(0xd0d5da);
            accent(Color::fromRgb(0x2794fb));
        }

        Shape shape(Primitive key, Rect r) const override
        {
            if (key == Primitive::Button)
            {
                return Shape::capsule();
            }

            if (key == Primitive::Field)
            {
                return Shape::rectangle(2);
            }

            return Style::shape(key, r);
        }

        bool decorate(Primitive id, const StyleOption& o, Decoration& surface) const override
        {
            const auto& c  = colors(o);
            const auto  st = o.states;
            auto&       b  = surface.box;
            switch (id)
            {
                case Primitive::Indicator:
                case Primitive::Handle:
                case Primitive::Button:
                case Primitive::Progress:
                {
                    const bool plain  = id == Primitive::Indicator && !st.testFlag(State::Checked);
                    const auto ink    = plain ? c.track : c.accent.color(st);
                    const auto edge   = mix(ink, c.text, 42);
                    const auto gloss  = mix(ink, c.field, pressed(st) ? 44 : 85);
                    const auto bottom = mix(ink, c.field, pressed(st) ? 20 : 55);
                    surface.shade(o.rect,
                                  {
                                      {0, ink},
                                      {0.13f, gloss},
                                      {0.47f, mix(ink, c.field, 38)},
                                      {0.51f, ink},
                                      {0.86f, bottom},
                                      {1, ink}
                    });

                    b.border = Pen(edge, 1);
                    if (id == Primitive::Button)
                    {
                        surface.shadow(alpha(c.text, 85), {0, 2}, 4, pressed(st));
                    }

                    return true;
                }

                case Primitive::Field:
                case Primitive::Track:
                    b.background = id == Primitive::Field ? c.field : c.track;
                    b.border     = Pen(c.border, 1);
                    surface.shadow(alpha(c.text, 88), {0, 2}, 4, true);
                    return true;
                default:
                    return false;
            }
        }
    };

} // namespace detail
} // namespace qotik

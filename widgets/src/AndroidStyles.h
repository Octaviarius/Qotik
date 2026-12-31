#pragma once
#include "Theme.h"
namespace qotik
{
namespace detail
{

    class HoloStyle final : public ThemedStyle
    {
    public:
        HoloStyle()
        {
            neutral               = true;
            metrics.radius        = 1;
            metrics.indicatorSize = 22;
            metrics.minimumHeight = 42;
            palette.window        = Color::fromRgb(0x141414);
            palette.panel         = Color::fromRgb(0x272727);
            palette.field         = Color::fromRgb(0x1e1e1e);
            palette.track         = Color::fromRgb(0x484848);
            palette.border        = Color::fromRgb(0x868686);
            palette.muted         = Color::fromRgb(0xaaaaaa);
            palette.text = palette.caret = Color::White;
            palette.onSelection          = Color::Black;
            palette.textSelection        = Color::fromRgb(0x126c87);
            accent(Color::fromRgb(0x33b5e5));
        }

        Shape shape(Primitive key, Rect) const override
        {
            return key == Primitive::Handle ? Shape::capsule() : Shape::rectangle(1);
        }

        float metric(Metric key) const override
        {
            return key == Metric::TrackWidth ? 3 : Style::metric(key);
        }

        Color checkInk(const Palette& c, States s) const override
        {
            return c.accent.color(s);
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            const auto r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            const auto& c = colors(option);
            if (id == Primitive::Field)
            {
                const bool focused = option.states.testFlag(State::Focused);
                const auto line    = focused ? c.focus : c.border;
                p.fillRect(r, c.field);
                const int edge = (std::min)(r.height(), focused ? 2 : 1);
                const int tick = (std::min)(r.height(), 6);
                p.fillRect(Rect(r.x(), r.bottom() - edge, r.width(), edge), line);
                for (int x : {r.left(), r.right() - 1})
                {
                    p.fillRect(Rect(x, r.bottom() - tick, 1, tick), line);
                }

                return;
            }

            ThemedStyle::drawPrimitive(p, id, option);
        }

        bool decorate(Primitive id, const StyleOption& o, Decoration& surface) const override
        {
            const auto& c   = colors(o);
            const auto  st  = o.states;
            const auto  ink = c.accent.color(st);
            auto&       b   = surface.box;
            switch (id)
            {
                case Primitive::Button:
                {
                    const auto base = pressed(st) ? mix(c.panel, ink, 79) :
                                                    mix(c.panel, c.text, st.testFlag(State::Hovered) ? 35 : 18);
                    surface.shade(o.rect,
                                  {
                                      {0, mix(base, c.text, 7)},
                                      {1, base}
                    });

                    b.border = Pen(pressed(st) ? ink : mix(c.panel, c.text, 31), 1);
                    return true;
                }

                case Primitive::Indicator:
                    b.background = c.field;
                    b.border     = Pen(st.testFlag(State::Checked) ? ink : c.border, 2);
                    return true;
                case Primitive::Handle:
                    b.background              = alpha(ink, 90);
                    b.border                  = Pen(ink, 1);
                    surface.fx.outline.pen    = Pen(ink, 5);
                    surface.fx.outline.offset = -11;
                    return true;
                default:
                    return false;
            }
        }
    };

    class MaterialStyle final : public ThemedStyle
    {
    public:
        MaterialStyle()
        {
            metrics.radius        = 4;
            metrics.spacing       = 12;
            metrics.indicatorSize = 20;
            metrics.minimumHeight = 40;
            metrics.padding       = 12;
            palette.window        = Color::fromRgb(0xfff7ff);
            palette.text = palette.caret = Color::fromRgb(0x1d1b20);
            palette.field                = Color::fromRgb(0xece6f0);
            palette.track                = Color::fromRgb(0xe6e0e9);
            palette.border               = Color::fromRgb(0x79747e);
            accent(Color::fromRgb(0x6750a4));
        }

        Shape shape(Primitive key, Rect r) const override
        {
            if (key == Primitive::Button)
            {
                return Shape::capsule();
            }

            if (key == Primitive::Field)
            {
                return Shape::rectangle({6, 6, 0, 0});
            }

            if (key == Primitive::Indicator)
            {
                return Shape::rectangle(3);
            }

            return Style::shape(key, r);
        }

        float metric(Metric key) const override
        {
            return key == Metric::TrackWidth ? 5 : Style::metric(key);
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            const auto& c = colors(option);
            const auto  r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            if (id == Primitive::Field)
            {
                p.fillPath(outline(id, r), c.field);
                const bool focused = option.states.testFlag(State::Focused);
                const int  width   = (std::min)(r.height(), focused ? 2 : 1);
                p.fillRect(Rect(r.x(), r.bottom() - width, r.width(), width), focused ? c.focus : c.border);
                return;
            }

            ThemedStyle::drawPrimitive(p, id, option);
        }

        bool decorate(Primitive id, const StyleOption& o, Decoration& surface) const override
        {
            const auto& c   = colors(o);
            const auto  st  = o.states;
            const auto  ink = c.accent.color(st);
            auto&       b   = surface.box;
            switch (id)
            {
                case Primitive::Button:
                    b.background = pressed(st) ? mix(c.accent.normal, c.onAccent, 19) : ink;
                    if (st.testFlag(State::Enabled) && !pressed(st))
                    {
                        const bool hover = st.testFlag(State::Hovered);
                        surface.shadow(alpha(c.text, hover ? 64 : 38), {0, hover ? 3.f : 1.f}, hover ? 6.f : 3.f);
                    }

                    return true;
                case Primitive::Indicator:
                {
                    const auto* mark = styleOptionCast<MarkOption>(o);
                    if (mark && mark->indicator == IndicatorType::Radio)
                    {
                        b.border = Pen(st.testFlag(State::Checked) ? ink : c.border, 2);
                        if (st.testFlag(State::Checked))
                        {
                            b.background = ink;
                        }

                        return true;
                    }

                    b.background = st.testFlag(State::Checked) ? ink : Color::Transparent;
                    b.border     = Pen(st.testFlag(State::Checked) ? ink : c.border, 2);
                    return true;
                }

                case Primitive::Focus:
                    if (!st.testFlag(State::Focused))
                    {
                        return false;
                    }

                    surface.fx.outline.pen    = Pen(c.onAccent, 2);
                    surface.fx.outline.offset = -4;
                    return true;
                default:
                    return false;
            }
        }
    };

} // namespace detail
} // namespace qotik

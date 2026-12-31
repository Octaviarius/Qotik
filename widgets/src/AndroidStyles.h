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
            font                  = Font("Roboto", 16);
            progressThickness     = 4;
            scrollThickness       = 5;
            neutral               = true;
            metrics.radius        = 1;
            metrics.indicatorSize = 22;
            metrics.minimumHeight = 42;
            palette.window        = Color::fromRgb(0x080808);
            palette.panel         = Color::fromRgb(0x181818);
            palette.field         = Color::fromRgb(0x111111);
            palette.track         = Color::fromRgb(0x484848);
            palette.border        = Color::fromRgb(0x797979);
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

            const auto& c    = colors(option);
            const auto* mark = styleOptionCast<MarkOption>(option);
            if (id == Primitive::Arrow && mark && mark->element == Primitive::Field)
            {
                const float side = float((std::min)(r.width(), r.height())) / 3;
                const auto  end  = PointF(float(r.right()), float(r.bottom()));
                PainterPath path;
                path.moveTo(end - PointF(side, 0));
                path.lineTo(end - PointF(0, side));
                path.lineTo(end);
                path.closeSubpath();
                p.fillPath(path, option.states.testFlag(State::Focused) ? c.focus : c.border);
                return;
            }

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
                                                    mix(c.panel, c.text, st.testFlag(State::Hovered) ? 27 : 12);
                    surface.shade(o.rect,
                                  {
                                      {0, mix(base, c.text, 4)},
                                      {1, base}
                    });

                    b.border = Pen(pressed(st) ? ink : mix(c.panel, c.text, 18), 1);
                    return true;
                }

                case Primitive::Indicator:
                    b.background = Color::Transparent;
                    b.border     = Pen(st.testFlag(State::Checked) ? ink : c.border, 2);
                    return true;
                case Primitive::Handle:
                {
                    b.background              = alpha(ink, 90);
                    b.border                  = Pen(ink, 1);
                    const int side            = (std::min)(o.rect.width(), o.rect.height());
                    surface.fx.outline.pen    = Pen(ink, side * .23f);
                    surface.fx.outline.offset = -side * .5f;
                    return true;
                }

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
            thumbSize             = {4, 32};
            tabFace               = detail::TabFace::Pill;
            font                  = Font("Roboto", 14);
            progressThickness     = 4;
            scrollThickness       = 5;
            metrics.radius        = 4;
            metrics.spacing       = 12;
            metrics.indicatorSize = 18;
            metrics.minimumHeight = 40;
            metrics.padding       = 12;
            palette.window        = Color::fromRgb(0xfffbfe);
            palette.text = palette.caret = Color::fromRgb(0x1c1b1f);
            palette.field                = Color::fromRgb(0xe7e0ec);
            palette.track                = Color::fromRgb(0xe7e0ec);
            palette.border               = Color::fromRgb(0x79747e);
            accent(Color::fromRgb(0x6750a4));
        }

        Color buttonInk(const Palette& c, States st) const override
        {
            return st.testFlag(State::Enabled) ? c.onAccent : mix(c.window, c.text, 38);
        }

        Color radioInk(const Palette& c, States st) const override
        {
            return c.accent.color(st);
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
            return key == Metric::TrackWidth ? 4 : Style::metric(key);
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
                {
                    const bool     enabled = st.testFlag(State::Enabled);
                    const bool     hover   = st.testFlag(State::Hovered);
                    const unsigned layer   = pressed(st) ? 12 : hover ? 8 : 0;
                    b.background = enabled ? mix(c.accent.normal, c.onAccent, layer) : mix(c.window, c.text, 12);
                    if (enabled && hover && !pressed(st))
                    {
                        surface.shadow(alpha(c.text, 55), {0, 1}, 3);
                    }

                    return true;
                }

                case Primitive::Indicator:
                {
                    const auto* mark = styleOptionCast<MarkOption>(o);
                    if (mark && mark->indicator == IndicatorType::Radio)
                    {
                        b.border = Pen(st.testFlag(State::Checked) ? ink : c.border, 2);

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

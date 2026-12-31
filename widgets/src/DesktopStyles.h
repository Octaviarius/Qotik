#pragma once
#include "Theme.h"
namespace qotik
{
namespace detail
{

    class FluentStyle final : public ThemedStyle
    {
    public:
        FluentStyle()
        {
            tabFace               = detail::TabFace::Fluent;
            font                  = Font("Segoe UI", 14);
            progressThickness     = 3;
            scrollThickness       = 6;
            metrics.minimumHeight = 32;
            neutral               = true;
            metrics.radius        = 4;
            palette.window        = Color::fromRgb(0xf3f3f3);
            palette.text          = Color::fromRgb(0x202020);
            palette.track         = Color::fromRgb(0xb7b7b7);
            palette.border        = Color::fromRgb(0xd3d3d3);
            palette.muted         = Color::fromRgb(0x747474);
            accent(Color::fromRgb(0x0067c0));
            palette.focus = palette.text;
        }

        float metric(Metric key) const override
        {
            return key == Metric::TrackWidth ? 4 : Style::metric(key);
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            const auto r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            const auto& c = colors(option);
            if (id == Primitive::Handle && !rangeOf(option, Control::ScrollBar))
            {
                Box outer;
                outer.shape      = Shape::capsule();
                outer.border     = Pen(c.border, 1);
                outer.background = c.field;
                p.drawBox(r, outer);
                const int side   = (std::min)(r.width(), r.height());
                const int inset  = side
                                 * (pressed(option.states)                 ? 3 :
                                    option.states.testFlag(State::Hovered) ? 1 :
                                                                             2)
                                 / 10;
                outer.border     = Pen(Color::Transparent, 0);
                outer.background = c.accent.color(option.states);
                p.drawBox(r.adjusted(inset, inset, -inset, -inset), outer);
                return;
            }

            if (id == Primitive::Field)
            {
                CommonStyle::drawPrimitive(p, id, option);
                const bool active = option.states.testFlag(State::Focused);
                const int  height = (std::min)(r.height(), active ? 2 : 1);
                p.save();
                p.intersectClipRect(Rect(r.left(), r.bottom() - height, r.width(), height));
                p.fillPath(outline(id, r), active ? c.accent.color(option.states) : c.muted);
                p.restore();
                return;
            }

            ThemedStyle::drawPrimitive(p, id, option);
        }

        bool decorate(Primitive id, const StyleOption& option, Decoration& surface) const override
        {
            const auto& c = colors(option);
            if (id == Primitive::Button)
            {
                const bool hover       = option.states.testFlag(State::Hovered);
                const bool down        = pressed(option.states);
                surface.box.background = mix(c.panel, c.window, down ? 78 : hover ? 55 : 15);
                surface.box.border     = Pen(mix(c.border, c.panel, 32), 1);
                if (!pressed(option.states))
                {
                    surface.shadow(alpha(c.text, 34), {0, 1});
                }

                return true;
            }

            if (id == Primitive::Focus && option.states.testFlag(State::Focused))
            {
                surface.box.border        = Pen(c.text, 2);
                surface.fx.outline.pen    = Pen(c.panel, 1);
                surface.fx.outline.offset = -3;
                return true;
            }

            return false;
        }
    };

    class AdwaitaStyle final : public ThemedStyle
    {
    public:
        AdwaitaStyle()
        {
            tabFace               = detail::TabFace::Segmented;
            font                  = Font("Cantarell", 15);
            neutral               = true;
            scrollThickness       = 6;
            progressThickness     = 6;
            metrics.minimumHeight = 34;
            metrics.radius        = 9;
            metrics.spacing       = 10;
            metrics.indicatorSize = 18;
            palette.window        = Color::fromRgb(0xfafafa);
            palette.text          = Color::fromRgb(0x28282a);
            palette.border        = Color::fromRgb(0xdeddda);
            palette.track         = Color::fromRgb(0xd9d9db);
            accent(Color::fromRgb(0x3584e4));
        }

        Shape shape(Primitive key, Rect r) const override
        {
            if (key == Primitive::Indicator)
            {
                return Shape::rectangle(5);
            }

            return Style::shape(key, r);
        }

        bool decorate(Primitive id, const StyleOption& option, Decoration& surface) const override
        {
            const auto& c  = colors(option);
            const auto  st = option.states;
            auto&       b  = surface.box;
            switch (id)
            {
                case Primitive::Button:
                    b.background = mix(c.window, c.text, pressed(st) ? 21 : st.testFlag(State::Hovered) ? 13 : 8);

                    return true;
                case Primitive::Field:
                case Primitive::Panel:
                    b.background = id == Primitive::Field ? c.field : c.panel;
                    b.border     = Pen(st.testFlag(State::Focused) ? c.focus : c.border,
                                       st.testFlag(State::Focused) ? 2.f : 1.f);
                    return true;
                case Primitive::Handle:
                    b.background = c.field;
                    b.border     = Pen(mix(c.border, c.text, 15), 1);
                    return true;
                case Primitive::Focus:
                    if (!st.testFlag(State::Focused))
                    {
                        return false;
                    }

                    surface.fx.outline.pen    = Pen(c.focus, 2);
                    surface.fx.outline.offset = -4;
                    return true;
                default:
                    return false;
            }
        }
    };

    class BreezeStyle final : public ThemedStyle
    {
    public:
        BreezeStyle()
        {
            tabFace               = detail::TabFace::Breeze;
            font                  = Font("Noto Sans", 14);
            progressThickness     = 6;
            scrollThickness       = 8;
            metrics.minimumHeight = 30;
            neutral               = true;
            metrics.radius        = 4;
            metrics.indicatorSize = 18;
            palette.window        = Color::fromRgb(0xeff0f1);
            palette.panel         = Color::fromRgb(0xfcfcfc);
            palette.muted         = Color::fromRgb(0x707d8a);
            palette.text          = Color::fromRgb(0x232629);
            palette.border        = Color::fromRgb(0xa4a8aa);
            palette.track         = Color::fromRgb(0xbfc6cc);
            accent(Color::fromRgb(0x3daee9));
        }

        float metric(Metric key) const override
        {
            return key == Metric::TrackWidth ? 4 : Style::metric(key);
        }

        Color checkInk(const Palette& c, States s) const override
        {
            return s.testFlag(State::Enabled) ? c.text : c.muted;
        }

        bool decorate(Primitive id, const StyleOption& option, Decoration& surface) const override
        {
            const auto& c      = colors(option);
            const auto  st     = option.states;
            const auto  ink    = c.accent.color(st);
            const bool  active = pressed(st) || st.testFlag(State::Hovered) || st.testFlag(State::Focused)
                              || st.testFlag(State::Checked);
            auto&       b      = surface.box;
            switch (id)
            {
                case Primitive::Button:
                case Primitive::Handle:
                    b.background = mix(c.panel, ink, pressed(st) ? 33 : active ? 14 : 0);
                    b.border     = Pen(active ? ink : c.border, 1);
                    return true;
                case Primitive::Indicator:
                case Primitive::Field:
                    b.background = active ? mix(c.field, ink, 19) : c.field;
                    b.border     = Pen(active ? ink : c.border, 1);
                    return true;
                case Primitive::Focus:
                    if (!st.testFlag(State::Focused))
                    {
                        return false;
                    }

                    b.border = Pen(ink, 2);
                    return true;
                default:
                    return false;
            }
        }
    };

} // namespace detail
} // namespace qotik

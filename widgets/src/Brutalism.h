#pragma once
#include "Theme.h"
namespace qotik
{
namespace detail
{

    class BrutalismStyle final : public ThemedStyle
    {
    public:
        BrutalismStyle()
        {
            raisedTools         = true;
            tabFace             = detail::TabFace::Outlined;
            metrics.radius      = 0;
            metrics.focusWidth  = 2;
            metrics.borderWidth = 2;
            palette.window      = Color::fromRgb(0xffde18);
            palette.text        = Color::fromRgb(0x121212);
            palette.onAccent    = palette.text;
            palette.onSelection = palette.text;
            palette.border      = palette.text;
            palette.track       = Color::White;
            accent(Color::fromRgb(0xc4f64f));
            palette.accent.hovered = Color::fromRgb(0xd3ff72);
            palette.accent.pressed = Color::fromRgb(0xade037);
            palette.focus          = Color::fromRgb(0x7244fb);
            palette.muted          = Color::fromRgb(0x464646);
            font                   = Font("Arial", 15);
            font.setBold(true);
        }

        Shape shape(Primitive key, Rect) const override
        {
            return key == Primitive::Handle ? Shape::rectangle(2) : Shape::rectangle();
        }

        float metric(Metric key) const override
        {
            return key == Metric::TrackWidth ? 10 : Style::metric(key);
        }

        bool decorate(Primitive id, const StyleOption& option, Decoration& surface) const override
        {
            const auto& c      = colors(option);
            const auto  states = option.states;
            const auto  ink    = states.testFlag(State::Enabled) ? c.text : c.muted;
            auto&       b      = surface.box;
            b.border           = Pen(ink, 2);
            switch (id)
            {
                case Primitive::Button:
                {
                    b.background = c.accent.color(states);
                    if (!pressed(states))
                    {
                        surface.shadow(ink, {2, 2});
                    }

                    return true;
                }

                case Primitive::Indicator:
                    b.background = states.testFlag(State::Checked) ? c.accent.color(states) : c.field;
                    return true;
                case Primitive::Track:
                    b.background = c.track;
                    return true;
                case Primitive::Field:
                    b.background = c.field;
                    return true;
                case Primitive::Handle:
                case Primitive::Progress:
                    b.background = c.accent.color(states);
                    return true;
                case Primitive::Focus:
                    if (!states.testFlag(State::Focused))
                    {
                        return false;
                    }

                    b.border                  = Pen(Color::Transparent, 0);
                    surface.fx.outline.pen    = Pen(c.focus, 2);
                    surface.fx.outline.offset = -5;
                    return true;
                default:
                    return false;
            }
        }
    };

} // namespace detail
} // namespace qotik

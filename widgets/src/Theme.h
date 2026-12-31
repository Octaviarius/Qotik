#pragma once
#include "StyleDrawing.h"

#include <cmath>
#include <qotik/gui/Box.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>

namespace qotik
{
namespace detail
{
    inline Color mix(Color first, Color second, unsigned percent)
    {
        const auto channel = [percent](unsigned a, unsigned b) {
            return static_cast<std::uint8_t>((a * (100 - percent) + b * percent + 50) / 100);
        };

        return {channel(first.red(), second.red()),
                channel(first.green(), second.green()),
                channel(first.blue(), second.blue()),
                channel(first.alpha(), second.alpha())};
    }

    inline bool pressed(States states)
    {
        return states.testFlag(State::Enabled) && states.testFlag(State::Pressed);
    }

    inline Color alpha(Color c, std::uint8_t a)
    {
        return {c.red(), c.green(), c.blue(), a};
    }

    // Scoped storage for paint parameters. Pointers stay local to the style call.
    struct Decoration
    {
        Box        box;
        BoxEffects fx;
        Gradient   gradient {};
        bool       measuring = false;

        Decoration(Shape shape)
        {
            box.shape   = shape;
            box.effects = &fx;
        }

        Decoration(const Decoration&)            = delete;
        Decoration& operator=(const Decoration&) = delete;

        void shade(Rect r, std::initializer_list<GradientStop> stops)
        {
            if (measuring)
            {
                return;
            }

            gradient.start = PointF(r.topLeft());
            gradient.end   = gradient.start + PointF(0, float(r.height()));
            gradient.stops = stops;
            fx.backgrounds.emplace_back(gradient);
        }

        void shadow(Color color, PointF offset, float blur = 0, bool inset = false, float spread = 0)
        {
            if (measuring && inset)
            {
                return;
            }

            Shadow s;
            s.color  = color;
            s.offset = offset;
            s.blur   = blur;
            s.inset  = inset;
            s.spread = spread;
            fx.shadows.push_back(s);
        }
    };

    class ThemedStyle : public CommonStyle
    {
    public:
        Rect visualBounds(Control id, const StyleOption& option) const override
        {
            if (id != Control::Button || option.rect.isEmpty())
            {
                return option.rect;
            }

            Decoration surface(shape(Primitive::Button, option.rect));
            surface.measuring = true;
            if (!decorate(Primitive::Button, option, surface))
            {
                return option.rect;
            }

            const auto bounds = surface.box.visualBounds(RectF(option.rect));
            const auto x = int(std::floor(bounds.left())), y = int(std::floor(bounds.top()));
            return option.rect.united({x, y, int(std::ceil(bounds.right())) - x, int(std::ceil(bounds.bottom())) - y});
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            const auto r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            if (id == Primitive::Text && neutral)
            {
                const auto* label = styleOptionCast<TextOption>(option);
                if (label && label->role == TextRole::OnAccent && !option.states.testFlag(State::Selected))
                {
                    TextOption text = *label;
                    text.role       = TextRole::Normal;
                    CommonStyle::drawPrimitive(p, id, text);
                    return;
                }
            }

            const auto* mark   = styleOptionCast<MarkOption>(option);
            const bool  radio  = id == Primitive::Indicator && mark && mark->indicator == IndicatorType::Radio;
            const auto  target = id == Primitive::Focus && mark ? mark->element : id;
            Decoration  surface(radio ? Shape::ellipse() : shape(target, r));
            if (!decorate(id, option, surface))
            {
                CommonStyle::drawPrimitive(p, id, option);
                return;
            }

            p.drawBox(r, surface.box);
            if (id == Primitive::Indicator && option.states.testFlag(State::Checked))
            {
                const auto ink = checkInk(colors(option), option.states);
                if (radio)
                {
                    const auto bounds = RectF(r);
                    const auto radius = (std::min)(bounds.width(), bounds.height()) * 0.23f;
                    Box        dot;
                    dot.shape      = Shape::ellipse();
                    dot.background = ink;
                    p.drawBox({bounds.center().x() - radius, bounds.center().y() - radius, 2 * radius, 2 * radius},
                              dot);
                }
                else
                {
                    drawCheck(p, r, ink);
                }
            }
        }

    protected:
        bool          neutral                                                                      = false;
        virtual bool  decorate(Primitive id, const StyleOption& option, Decoration& surface) const = 0;
        virtual Color checkInk(const Palette& colors, States) const
        {
            return colors.onAccent;
        }

        void accent(Color c)
        {
            palette.accent.normal   = c;
            palette.accent.hovered  = mix(c, Color::White, 12);
            palette.accent.pressed  = mix(c, Color::Black, 20);
            palette.accent.disabled = mix(c, palette.window, 55);
            palette.selection       = c;
            palette.focus           = c;
        }
    };
} // namespace detail
} // namespace qotik

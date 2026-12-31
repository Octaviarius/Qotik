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

    inline bool rangeOf(const StyleOption& option, Control control)
    {
        const auto* range = styleOptionCast<SliderOption>(option);
        return range && range->control == control;
    }

    // Use whole pixel rows to keep the small Windows glyphs sharp at unit scale.
    inline void drawWindowsMark(Painter& p, const MarkOption& mark, const Palette& c, Color ink)
    {
        const auto r    = mark.rect;
        const int  side = (std::min)(r.width(), r.height());
        if (side <= 0)
        {
            return;
        }

        const auto center = r.center();
        if (mark.element == Primitive::Indicator)
        {
            const int half = (std::min)(4, (side - 1) / 2);
            Rect      frame(center.x() - half, center.y() - half, half * 2 + 1, half * 2 + 1);
            p.fillRect(frame, c.border);
            if (half >= 2)
            {
                p.fillRect(frame.adjusted(1, 1, -1, -1), c.field);
                const int arm = half - 2;
                p.fillRect(Rect(center.x() - arm, center.y(), 2 * arm + 1, 1), ink);
                if (mark.direction == Direction::Right)
                {
                    p.fillRect(Rect(center.x(), center.y() - arm, 1, 2 * arm + 1), ink);
                }
            }

            return;
        }

        const bool vertical = mark.direction == Direction::Up || mark.direction == Direction::Down;
        const bool forward  = mark.direction == Direction::Down || mark.direction == Direction::Right;
        const int  rows     = (std::min)(4, (side + 1) / 2);
        const int  start    = vertical ? r.y() + (r.height() - rows) / 2 : r.x() + (r.width() - rows) / 2;
        for (int i = 0; i < rows; ++i)
        {
            const int pos = start + (forward ? rows - 1 - i : i);
            p.fillRect(vertical ? Rect(center.x() - i, pos, 2 * i + 1, 1) : Rect(pos, center.y() - i, 1, 2 * i + 1),
                       ink);
        }
    }

    // Scoped storage for paint parameters. Pointers stay local to the style call.
    struct Decoration
    {
        Box        box;
        BoxEffects fx;
        Gradient   gradient {};
        bool       measuring = false;
        bool       embedded  = false;

        Decoration(Shape shape)
        {
            box.shape   = shape;
            box.effects = &fx;
        }

        Decoration(const Decoration&)            = delete;
        Decoration& operator=(const Decoration&) = delete;

        void shade(Rect r, std::initializer_list<GradientStop> stops, bool across = false)
        {
            if (measuring)
            {
                return;
            }

            gradient.start = PointF(r.topLeft());
            gradient.end   = gradient.start + (across ? PointF(float(r.width()), 0) : PointF(0, float(r.height())));
            gradient.stops = stops;
            fx.backgrounds.emplace_back(gradient);
        }

        void shadow(Color color, PointF offset, float blur = 0, bool inset = false, float spread = 0)
        {
            if ((measuring && inset) || (embedded && !inset))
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
        Size sizeFromContents(Control id, Size size, const StyleOption& option) const override
        {
            if (id == Control::ProgressBar && progressThickness > 0)
            {
                return {size.width(), progressThickness};
            }

            return Style::sizeFromContents(id, size, option);
        }

        Rect partRect(Control id, PartId part, const StyleOption& o) const override
        {
            auto r = Style::partRect(id, part, o);
            if (id == Control::ProgressBar && progressThickness > 0
                && (part == StylePart::Track || part == StylePart::Contents))
            {
                const auto* range = styleOptionCast<SliderOption>(o);
                if (range && range->orientation == Orientation::Vertical && r.width() > progressThickness)
                {
                    return {r.x() + (r.width() - progressThickness) / 2, r.y(), progressThickness, r.height()};
                }

                if (range && range->orientation == Orientation::Horizontal && r.height() > progressThickness)
                {
                    return {r.x(), r.y() + (r.height() - progressThickness) / 2, r.width(), progressThickness};
                }
            }

            return r;
        }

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

            const auto* mark = styleOptionCast<MarkOption>(option);
            if (scrollThickness > 0)
            {
                const auto& c      = colors(option);
                const auto  st     = option.states;
                const bool  active = pressed(st) || st.testFlag(State::Hovered);
                if (mark && mark->element == Primitive::Button && (id == Primitive::Button || id == Primitive::Arrow))
                {
                    if (id == Primitive::Button)
                    {
                        if (active)
                        {
                            p.fillRect(r, alpha(c.text, 26));
                        }
                    }
                    else
                    {
                        MarkOption arrow = *mark;
                        arrow.element    = Primitive::Panel;
                        CommonStyle::drawPrimitive(p, id, arrow);
                    }

                    return;
                }

                if (rangeOf(option, Control::ScrollBar) && (id == Primitive::Track || id == Primitive::Handle))
                {
                    const bool vertical = styleOptionCast<SliderOption>(option)->orientation == Orientation::Vertical;
                    const int  side     = vertical ? r.width() : r.height();
                    const int  size     = scrollThickness + (active ? 2 : 0);
                    const int  gap      = (std::max)(0, (side - size) / 2);
                    Box        bar;
                    bar.shape      = Shape::capsule();
                    bar.background = alpha(c.text, id == Primitive::Track ? 14 : active ? 158 : 105);
                    p.drawBox(vertical ? r.adjusted(gap, 0, -gap, 0) : r.adjusted(0, gap, 0, -gap), bar);
                    return;
                }
            }

            const bool radio  = id == Primitive::Indicator && mark && mark->indicator == IndicatorType::Radio;
            const auto target = id == Primitive::Focus && mark ? mark->element : id;
            Decoration surface(radio ? Shape::ellipse() : shape(target, r));
            // End buttons share their edges with the track and have no shadow margin.
            surface.embedded = id == Primitive::Button && mark && mark->element == Primitive::Button;
            if (!decorate(id, option, surface))
            {
                CommonStyle::drawPrimitive(p, id, option);
                return;
            }

            p.drawBox(r, surface.box);
            if (id == Primitive::Indicator && option.states.testFlag(State::Checked))
            {
                const auto ink = radio ? radioInk(colors(option), option.states) :
                                         checkInk(colors(option), option.states);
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
        int          scrollThickness                                                              = 0;
        int          progressThickness                                                            = 0;
        bool         neutral                                                                      = false;
        virtual bool decorate(Primitive id, const StyleOption& option, Decoration& surface) const = 0;
        Color        buttonInk(const Palette& c, States states) const override
        {
            return neutral ? (states.testFlag(State::Enabled) ? c.text : c.muted) : c.onAccent;
        }

        virtual Color radioInk(const Palette& c, States states) const
        {
            return checkInk(c, states);
        }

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

#include "StyleDrawing.h"
#include "StyleFactories.h"

#include <algorithm>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>

namespace qotik
{
namespace
{
    Color mix(Color first, Color second, unsigned percent)
    {
        const auto channel = [percent](unsigned a, unsigned b) {
            return static_cast<std::uint8_t>((a * (100 - percent) + b * percent + 50) / 100);
        };

        return {channel(first.red(), second.red()),
                channel(first.green(), second.green()),
                channel(first.blue(), second.blue()),
                channel(first.alpha(), second.alpha())};
    }

    bool pressed(States states)
    {
        return states.testFlag(State::Enabled) && states.testFlag(State::Pressed);
    }

    class SquareStyle : public CommonStyle
    {
    public:
        SquareStyle()
        {
            metrics.radius = 0;
        }
    };

    class RoundedStyle : public CommonStyle
    {
    public:
        PainterPath outline(Primitive element, Rect bounds) const override
        {
            if (element == Primitive::Button)
            {
                return detail::roundedOutline(bounds, (std::min)(bounds.width(), bounds.height()) * 0.5f);
            }

            return Style::outline(element, bounds);
        }
    };

    class SlantedStyle : public CommonStyle
    {
    public:
        PainterPath outline(Primitive element, Rect bounds) const override
        {
            if (element != Primitive::Button || bounds.isEmpty())
            {
                return Style::outline(element, bounds);
            }

            const RectF r(bounds);
            const float cut = (std::min)(r.height() * 0.48f, r.width() * 0.25f);
            PainterPath path;
            path.moveTo(r.left() + cut, r.top());
            path.lineTo(r.right(), r.top());
            path.lineTo(r.right() - cut, r.bottom());
            path.lineTo(r.left(), r.bottom());
            path.closeSubpath();
            return path;
        }
    };

    // Classic and Fusion use neutral button faces and unfilled check boxes.
    class BeveledStyle : public CommonStyle
    {
    public:
        Color face(States states) const
        {
            if (!states.testFlag(State::Enabled))
            {
                return palette.window;
            }

            const Color base = mix(palette.panel, palette.border, 40);
            return pressed(states) || states.testFlag(State::Hovered) ? mix(base, palette.accent.color(states), 15) :
                                                                        base;
        }

        void drawText(Painter& p, Rect r, States states, const std::string& text, Alignment alignment, TextRole role)
            const override
        {
            if (states.testFlag(State::Selected))
            {
                Style::drawText(p, r, states, text, alignment, role);
                return;
            }

            if (role == TextRole::OnAccent && pressed(states))
            {
                r = r.adjusted(2, 2, 0, 0);
            }

            Style::drawText(p, r, states, text, alignment, TextRole::Normal);
        }

        void drawIndicator(Painter& p, Rect r, States states, IndicatorType type) const override
        {
            if (type == IndicatorType::Radio)
            {
                Style::drawIndicator(p, r, states, type);
                return;
            }

            drawField(p, r, states);
            if (!r.isEmpty() && states.testFlag(State::Checked))
            {
                const Color ink = states.testFlag(State::Enabled) ? palette.text : palette.muted;
                detail::drawCheck(p, r, ink);
            }
        }
    };

    class ClassicStyle : public BeveledStyle
    {
    public:
        ClassicStyle()
        {
            metrics.radius        = 0;
            metrics.indicatorSize = 16;
            metrics.focusWidth    = 1;
        }

        void drawButton(Painter& p, Rect r, States states) const override
        {
            bevel(p, r, face(states), pressed(states));
        }

        void drawField(Painter& p, Rect r, States states) const override
        {
            bevel(p, r, pressed(states) ? palette.track : palette.field, true);
        }

        void drawFocus(Painter& p, Rect r, States states, Primitive element) const override
        {
            if (element != Primitive::Button || r.width() <= 8 || r.height() <= 8)
            {
                Style::drawFocus(p, r, states, element);
                return;
            }

            if (!states.testFlag(State::Focused))
            {
                return;
            }

            const Rect inner = r.adjusted(4, 4, -4, -4);
            for (int x = inner.left(); x < inner.right(); x += 2)
            {
                p.fillRect(Rect(x, inner.top(), 1, 1), palette.text);
                p.fillRect(Rect(x, inner.bottom() - 1, 1, 1), palette.text);
            }

            for (int y = inner.top() + 1; y < inner.bottom() - 1; y += 2)
            {
                p.fillRect(Rect(inner.left(), y, 1, 1), palette.text);
                p.fillRect(Rect(inner.right() - 1, y, 1, 1), palette.text);
            }
        }

    private:
        void bevel(Painter& p, Rect r, Color fill, bool sunken) const
        {
            if (r.isEmpty())
            {
                return;
            }

            p.fillRect(r, fill);
            const auto light  = mix(palette.panel, Color::White, 35);
            const auto shadow = mix(palette.border, Color::Black, 65);
            for (int i = 0; i < 2 && r.width() > 1 && r.height() > 1; ++i)
            {
                Color top    = i == 0 ? light : mix(light, palette.border, 65);
                Color bottom = i == 0 ? shadow : mix(shadow, fill, 45);
                if (sunken)
                {
                    std::swap(top, bottom);
                }

                p.fillRect(Rect(r.left(), r.top(), r.width() - 1, 1), top);
                p.fillRect(Rect(r.left(), r.top() + 1, 1, r.height() - 1), top);
                p.fillRect(Rect(r.right() - 1, r.top(), 1, r.height() - 1), bottom);
                p.fillRect(Rect(r.left() + 1, r.bottom() - 1, r.width() - 1, 1), bottom);
                r = r.adjusted(1, 1, -1, -1);
            }
        }
    };

    class FusionStyle : public BeveledStyle
    {
    public:
        FusionStyle()
        {
            metrics.radius        = 3;
            metrics.indicatorSize = 16;
        }

        void drawButton(Painter& p, Rect r, States states) const override
        {
            const auto path = outline(Primitive::Button, r);
            const auto base = states.testFlag(State::Focused) ? mix(face(states), palette.accent.color(states), 12) :
                                                                face(states);
            const auto rim  = mix(base, pressed(states) ? Color::Black : Color::White, 30);
            p.fillPath(path, base);
            p.strokePathInside(path, Pen(rim, 2 * metrics.borderWidth));
            p.strokePathInside(path, Pen(edge(states), metrics.borderWidth));
        }

        void drawField(Painter& p, Rect r, States states) const override
        {
            const auto path = outline(Primitive::Field, r);
            p.fillPath(path, pressed(states) ? palette.track : palette.field);
            p.strokePathInside(path, Pen(palette.window, 2 * metrics.borderWidth));
            p.strokePathInside(path, Pen(edge(states), metrics.borderWidth));
        }

        void drawFocus(Painter& p, Rect r, States states, Primitive element) const override
        {
            if (states.testFlag(State::Focused))
            {
                p.strokePathInside(outline(element, r), Pen(palette.accent.color(states), metrics.borderWidth));
            }
        }

    private:
        Color edge(States states) const
        {
            return states.testFlag(State::Hovered) || states.testFlag(State::Focused) ?
                       palette.accent.color(states) :
                       mix(palette.border, palette.text, 35);
        }
    };

    class ModernStyle : public CommonStyle
    {
    public:
        ModernStyle()
        {
            metrics.radius        = 4;
            metrics.indicatorSize = 20;
        }

        void drawButton(Painter& p, Rect r, States states) const override
        {
            const auto path = outline(Primitive::Button, r);
            const auto base = palette.accent.color(states);
            p.fillPath(path, base);
            p.strokePathInside(path, Pen(mix(base, palette.onAccent, 15), metrics.borderWidth));
        }

        void drawField(Painter& p, Rect r, States states) const override
        {
            const auto path = outline(Primitive::Field, r);
            p.fillPath(path, palette.field);
            p.strokePathInside(path, Pen(palette.border, metrics.borderWidth));
            const bool active = states.testFlag(State::Focused);
            const int  height = (std::min)(r.height(), active ? 2 : 1);
            if (height > 0)
            {
                p.save();
                p.intersectClipRect(Rect(r.left(), r.bottom() - height, r.width(), height));
                p.fillPath(path, active ? palette.accent.color(states) : palette.muted);
                p.restore();
            }
        }

        void drawFocus(Painter& p, Rect r, States states, Primitive element) const override
        {
            if (states.testFlag(State::Focused))
            {
                const auto path = outline(element, r);
                p.strokePathInside(path, Pen(palette.panel, metrics.focusWidth + metrics.borderWidth));
                p.strokePathInside(path, Pen(palette.text, metrics.focusWidth));
            }
        }
    };

    class GtkStyle : public CommonStyle
    {
    public:
        GtkStyle()
        {
            metrics.radius        = 10;
            metrics.spacing       = 10;
            metrics.indicatorSize = 18;
        }

        PainterPath outline(Primitive element, Rect bounds) const override
        {
            if (element == Primitive::Indicator)
            {
                return detail::roundedOutline(bounds, 5);
            }

            return Style::outline(element, bounds);
        }

        void drawButton(Painter& p, Rect r, States states) const override
        {
            const auto  path = outline(Primitive::Button, r);
            const Color base = palette.accent.color(states);
            p.fillPath(path, mix(base, Color::Black, 30));
            if (!pressed(states) && r.height() > 2)
            {
                p.fillPath(outline(Primitive::Button, r.adjusted(0, 0, 0, -2)), base);
            }
        }

        void drawFocus(Painter& p, Rect r, States states, Primitive element) const override
        {
            if (element == Primitive::Button && r.width() > 10 && r.height() > 10)
            {
                r = r.adjusted(3, 3, -3, -3);
            }

            Style::drawFocus(p, r, states, element);
        }

        void drawPanel(Painter& p, Rect r, States) const override
        {
            const auto path = outline(Primitive::Panel, r);
            p.fillPath(path, palette.panel);
            p.strokePathInside(path, Pen(palette.border, metrics.borderWidth));
        }
    };

    template <class T>
    std::unique_ptr<Style> makeStyle()
    {
        return std::unique_ptr<Style>(new T);
    }
} // namespace

detail::StyleFactories detail::builtInStyles()
{
    return {
        {           "flat",  makeStyle<CommonStyle>},
        {         "fusion",  makeStyle<FusionStyle>},
        {            "gtk",     makeStyle<GtkStyle>},
        {        "rounded", makeStyle<RoundedStyle>},
        {        "slanted", makeStyle<SlantedStyle>},
        {         "square",  makeStyle<SquareStyle>},
        {"windows-classic", makeStyle<ClassicStyle>},
        { "windows-modern",  makeStyle<ModernStyle>}
    };
}
} // namespace qotik

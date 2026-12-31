#include "Brutalism.h"
#include "StyleDrawing.h"
#include "StyleFactories.h"
#include "Theme.h"

#include <algorithm>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>

namespace qotik
{
namespace
{
    using detail::mix;
    using detail::pressed;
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
        Shape shape(Primitive element, Rect bounds) const override
        {
            if (element == Primitive::Button)
            {
                return Shape::capsule();
            }

            return Style::shape(element, bounds);
        }
    };

    class SlantedStyle : public CommonStyle
    {
    public:
        Shape shape(Primitive element, Rect bounds) const override
        {
            if (element != Primitive::Button || bounds.isEmpty())
            {
                return Style::shape(element, bounds);
            }

            const RectF r(bounds);
            const float cut = (std::min)(r.height() * 0.48f, r.width() * 0.25f);
            return Shape::slanted(cut);
        }
    };

    // Classic and Fusion use neutral button faces and unfilled check boxes.
    class BeveledStyle : public CommonStyle
    {
    public:
        Color face(States states, const Palette& palette) const
        {
            if (!states.testFlag(State::Enabled))
            {
                return palette.window;
            }

            const Color base = mix(palette.panel, palette.border, 40);
            return pressed(states) || states.testFlag(State::Hovered) ? mix(base, palette.accent.color(states), 15) :
                                                                        base;
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            const auto* label = styleOptionCast<TextOption>(option);
            if (id == Primitive::Text && label && label->role == TextRole::OnAccent
                && !option.states.testFlag(State::Selected))
            {
                TextOption text = *label;
                if (pressed(option.states))
                {
                    text.rect = text.rect.adjusted(2, 2, 0, 0);
                }

                text.role = TextRole::Normal;
                CommonStyle::drawPrimitive(p, id, text);
                return;
            }

            const auto* mark = styleOptionCast<MarkOption>(option);
            if (id == Primitive::Indicator && (!mark || mark->indicator == IndicatorType::Check))
            {
                drawPrimitive(p, Primitive::Field, option);
                if (!option.rect.isEmpty() && option.states.testFlag(State::Checked))
                {
                    const auto& palette = colors(option);
                    detail::drawCheck(p,
                                      option.rect,
                                      option.states.testFlag(State::Enabled) ? palette.text : palette.muted);
                }

                return;
            }

            CommonStyle::drawPrimitive(p, id, option);
        }
    };

    class ClassicStyle : public BeveledStyle
    {
    public:
        Shape shape(Primitive, Rect) const override
        {
            return Shape::rectangle();
        }

        float metric(Metric id) const override
        {
            return id == Metric::TrackWidth ? 5 : Style::metric(id);
        }

        ClassicStyle()
        {
            palette.window = palette.panel = Color::fromRgb(0xc0c0c0);
            palette.text                   = Color::Black;
            palette.border                 = Color::fromRgb(0x858585);
            palette.track                  = Color::fromRgb(0xeeeeee);
            palette.accent.normal = palette.selection = Color::fromRgb(0x000080);

            metrics.radius        = 0;
            metrics.indicatorSize = 16;
            metrics.focusWidth    = 1;
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            auto r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            const auto  states  = option.states;
            const auto& palette = colors(option);
            switch (id)
            {

                case Primitive::Indicator:
                {
                    const auto* mark = styleOptionCast<MarkOption>(option);
                    if (!mark || mark->indicator != IndicatorType::Radio)
                    {
                        BeveledStyle::drawPrimitive(p, id, option);
                        return;
                    }

                    detail::Decoration circle(Shape::ellipse());
                    circle.box.background = palette.field;
                    circle.fx.bevel.type  = Bevel::Sunken;
                    circle.fx.bevel.width = 2;
                    p.drawBox(r, circle.box);
                    if (states.testFlag(State::Checked))
                    {
                        Box dot;
                        dot.shape      = Shape::ellipse();
                        dot.background = states.testFlag(State::Enabled) ? palette.text : palette.muted;
                        const int gap  = (std::min)(r.width(), r.height()) / 4;
                        p.drawBox(r.adjusted(gap, gap, -gap, -gap), dot);
                    }

                    return;
                }

                case Primitive::Progress:
                {
                    if (r.height() <= 6 || r.width() <= r.height())
                    {
                        p.fillRect(r, palette.accent.color(states));
                    }
                    else
                    {
                        for (int x = r.left() + 2; x < r.right(); x += 11)
                        {
                            p.fillRect(Rect(x, r.y() + 2, (std::min)(9, r.right() - x), r.height() - 4),
                                       palette.accent.color(states));
                        }
                    }

                    return;
                }

                case Primitive::Handle:
                    bevel(p, r, palette, palette.panel, pressed(states));
                    return;
                case Primitive::Track:
                    bevel(p, r, palette, palette.track, true);
                    return;
                case Primitive::Button:
                {
                    bevel(p, r, palette, palette.panel, pressed(states));
                    return;
                }

                case Primitive::Field:
                {
                    bevel(p, r, palette, pressed(states) ? palette.track : palette.field, true);
                    return;
                }

                case Primitive::Focus:
                {
                    const auto* mark    = styleOptionCast<MarkOption>(option);
                    const auto  element = mark ? mark->element : Primitive::Panel;
                    if (element != Primitive::Button || r.width() <= 8 || r.height() <= 8)
                    {
                        CommonStyle::drawPrimitive(p, id, option);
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

                    return;
                }

                default:
                    BeveledStyle::drawPrimitive(p, id, option);
            }
        }

    private:
        void bevel(Painter& p, Rect r, const Palette& palette, Color fill, bool sunken) const
        {
            if (r.isEmpty())
            {
                return;
            }

            p.fillRect(r, fill);
            const auto light  = mix(palette.panel, Color::White, 95);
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
            palette.window        = Color::fromRgb(0xefefef);
            palette.panel         = Color::fromRgb(0xf6f6f6);
            palette.text          = Color::fromRgb(0x242424);
            palette.border        = Color::fromRgb(0xbcbcbc);
            palette.accent.normal = palette.selection = Color::fromRgb(0x2a82da);

            metrics.radius        = 3;
            metrics.indicatorSize = 16;
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            auto r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            const auto  states  = option.states;
            const auto& palette = colors(option);
            switch (id)
            {
                case Primitive::Handle:
                case Primitive::Button:
                {
                    const auto path = outline(id, r);
                    const auto base = states.testFlag(State::Focused) ?
                                          mix(face(states, palette), palette.accent.color(states), 12) :
                                          face(states, palette);
                    const auto rim  = mix(base, pressed(states) ? Color::Black : Color::White, 30);

                    const auto     top = mix(base, Color::White, 62), bottom = mix(base, Color::Black, 7);
                    const Gradient shade = {
                        {                                  0,                      float(r.top())},
                        {                                  0,                   float(r.bottom())},
                        0,
                        {{0, pressed(states) ? bottom : top}, {1, pressed(states) ? top : bottom}}
                    };

                    p.fillPath(path, shade);
                    p.strokePathInside(path, Pen(rim, 2 * metric(Metric::BorderWidth)));
                    p.strokePathInside(path, Pen(edge(states, palette), metric(Metric::BorderWidth)));
                    return;
                }

                case Primitive::Field:
                {
                    const auto path = outline(Primitive::Field, r);
                    p.fillPath(path, pressed(states) ? palette.track : palette.field);
                    p.strokePathInside(path, Pen(palette.window, 2 * metric(Metric::BorderWidth)));
                    p.strokePathInside(path, Pen(edge(states, palette), metric(Metric::BorderWidth)));
                    return;
                }

                case Primitive::Focus:
                {
                    const auto* mark    = styleOptionCast<MarkOption>(option);
                    const auto  element = mark ? mark->element : Primitive::Panel;
                    if (states.testFlag(State::Focused))
                    {
                        p.strokePathInside(outline(element, r),
                                           Pen(palette.accent.color(states), metric(Metric::BorderWidth)));
                    }

                    return;
                }

                default:
                    BeveledStyle::drawPrimitive(p, id, option);
            }
        }

    private:
        Color edge(States states, const Palette& palette) const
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

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            auto r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            const auto  states  = option.states;
            const auto& palette = colors(option);
            switch (id)
            {
                case Primitive::Button:
                {
                    const auto path = outline(Primitive::Button, r);
                    const auto base = palette.accent.color(states);
                    p.fillPath(path, base);
                    p.strokePathInside(path, Pen(mix(base, palette.onAccent, 15), metric(Metric::BorderWidth)));
                    return;
                }

                case Primitive::Field:
                {
                    const auto path = outline(Primitive::Field, r);
                    p.fillPath(path, palette.field);
                    p.strokePathInside(path, Pen(palette.border, metric(Metric::BorderWidth)));
                    const bool active = states.testFlag(State::Focused);
                    const int  height = (std::min)(r.height(), active ? 2 : 1);
                    if (height > 0)
                    {
                        p.save();
                        p.intersectClipRect(Rect(r.left(), r.bottom() - height, r.width(), height));
                        p.fillPath(path, active ? palette.accent.color(states) : palette.muted);
                        p.restore();
                    }

                    return;
                }

                case Primitive::Focus:
                {
                    const auto* mark    = styleOptionCast<MarkOption>(option);
                    const auto  element = mark ? mark->element : Primitive::Panel;
                    if (states.testFlag(State::Focused))
                    {
                        const auto path = outline(element, r);
                        p.strokePathInside(path,
                                           Pen(palette.panel,
                                               metric(Metric::FocusWidth) + metric(Metric::BorderWidth)));
                        p.strokePathInside(path, Pen(palette.text, metric(Metric::FocusWidth)));
                    }

                    return;
                }

                default:
                    CommonStyle::drawPrimitive(p, id, option);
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

        Shape shape(Primitive element, Rect bounds) const override
        {
            if (element == Primitive::Indicator)
            {
                return Shape::rectangle(5);
            }

            return Style::shape(element, bounds);
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            auto r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            const auto  states  = option.states;
            const auto& palette = colors(option);
            switch (id)
            {
                case Primitive::Button:
                {
                    const auto  path = outline(Primitive::Button, r);
                    const Color base = palette.accent.color(states);
                    p.fillPath(path, mix(base, Color::Black, 30));
                    if (!pressed(states) && r.height() > 2)
                    {
                        p.fillPath(outline(Primitive::Button, r.adjusted(0, 0, 0, -2)), base);
                    }

                    return;
                }

                case Primitive::Focus:
                {
                    const auto* mark    = styleOptionCast<MarkOption>(option);
                    const auto  element = mark ? mark->element : Primitive::Panel;
                    if (element == Primitive::Button && r.width() > 10 && r.height() > 10)
                    {
                        r = r.adjusted(3, 3, -3, -3);
                    }

                    MarkOption focus(option);
                    focus.rect    = r;
                    focus.element = element;
                    CommonStyle::drawPrimitive(p, id, focus);
                    return;
                }

                case Primitive::Panel:
                {
                    const auto path = outline(Primitive::Panel, r);
                    p.fillPath(path, palette.panel);
                    p.strokePathInside(path, Pen(palette.border, metric(Metric::BorderWidth)));
                    return;
                }

                default:
                    CommonStyle::drawPrimitive(p, id, option);
            }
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
        {      "brutalism", makeStyle<detail::BrutalismStyle>},
        {           "flat",            makeStyle<CommonStyle>},
        {         "fusion",            makeStyle<FusionStyle>},
        {            "gtk",               makeStyle<GtkStyle>},
        {        "rounded",           makeStyle<RoundedStyle>},
        {        "slanted",           makeStyle<SlantedStyle>},
        {         "square",            makeStyle<SquareStyle>},
        {"windows-classic",           makeStyle<ClassicStyle>},
        { "windows-modern",            makeStyle<ModernStyle>}
    };
}
} // namespace qotik

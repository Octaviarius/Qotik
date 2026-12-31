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

    enum class TabFace
    {
        Raised,
        Luna,
        Gloss,
        Sheet,
        Breeze,
        Segmented,
        Pill,
        Underline,
        Outlined,
        Inset,
        Glass,
        Flat,
        Fluent
    };

    // The pointer faces down on horizontal sliders and right on vertical sliders.
    inline PainterPath sliderPointer(Rect bounds, Orientation axis)
    {
        const bool  horizontal = axis == Orientation::Horizontal;
        const float width      = float(horizontal ? bounds.width() : bounds.height());
        const float height     = float(horizontal ? bounds.height() : bounds.width());
        const float shoulder   = height - (std::min)(height / 3, width / 2);
        const auto  point      = [&](float x, float y) {
            return PointF(bounds.topLeft()) + (horizontal ? PointF(x, y) : PointF(y, x));
        };

        PainterPath path;
        path.moveTo(point(0, 0));
        path.lineTo(point(width, 0));
        path.lineTo(point(width, shoulder));
        path.lineTo(point(width / 2, height));
        path.lineTo(point(0, shoulder));
        path.closeSubpath();
        return path;
    }

    class BuiltInStyle : public CommonStyle
    {
    public:
        Size sizeFromContents(Control id, Size size, const StyleOption& option) const override
        {
            auto        result = CommonStyle::sizeFromContents(id, size, option);
            const auto* slider = styleOptionCast<SliderOption>(option);
            if (id == Control::Slider && slider && !thumbSize.isEmpty())
            {
                if (slider->orientation == Orientation::Horizontal)
                {
                    result.setHeight(thumbSize.height());
                }
                else
                {
                    result.setWidth(thumbSize.height());
                }
            }

            return result;
        }

        Rect partRect(Control id, PartId part, const StyleOption& option) const override
        {
            const auto* slider = styleOptionCast<SliderOption>(option);
            if (id != Control::Slider || part != StylePart::Handle || !slider || thumbSize.isEmpty()
                || option.rect.isEmpty())
            {
                return CommonStyle::partRect(id, part, option);
            }

            const auto r          = option.rect;
            const bool horizontal = slider->orientation == Orientation::Horizontal;
            const int  length     = horizontal ? r.width() : r.height();
            const int  cross      = horizontal ? r.height() : r.width();
            const int  extent     = (std::min)(length, thumbSize.width());
            const int  thickness  = (std::min)(cross, thumbSize.height());
            const int  offset     = int(std::round((length - extent) * rangeFraction(*slider)));
            const int  inset      = (cross - thickness) / 2;
            return horizontal ? Rect(r.x() + offset, r.y() + inset, extent, thickness) :
                                Rect(r.x() + inset, r.y() + offset, thickness, extent);
        }

        PartId hitTest(Control id, Point point, const StyleOption& option) const override
        {
            const auto* slider = styleOptionCast<SliderOption>(option);
            if (id != Control::Slider || !pointed || !slider || !option.rect.contains(point))
            {
                return CommonStyle::hitTest(id, point, option);
            }

            const auto handle = partRect(id, StylePart::Handle, option);
            if (handle.contains(point)
                && sliderPointer(handle, slider->orientation).contains(PointF(point) + PointF(0.5f, 0.5f)))
            {
                return StylePart::Handle;
            }

            return contains(Primitive::Track, partRect(id, StylePart::Track, option), point) ? StylePart::Track :
                                                                                               StylePart::None;
        }

        void drawControl(Painter& p, Control id, const StyleOption& option) const override
        {
            const auto* tipText = id == Control::ToolTip && classicTips ? styleOptionCast<TextOption>(option) : nullptr;
            if (tipText && !option.rect.isEmpty())
            {
                const auto& c = colors(option);
                Box         tip;
                tip.background = mix(c.field, Color::fromRgb(0xffffb0), 40);
                tip.border     = Pen(c.text, 1);
                p.drawBox(option.rect, tip);
                auto label      = *tipText;
                label.alignment = Alignment::Center;
                drawPrimitive(p, Primitive::Text, label);
                return;
            }

            if (id == Control::ToolButton && raisedTools)
            {
                id = Control::Button;
            }

            CommonStyle::drawControl(p, id, option);
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& option) const override
        {
            if (id != Primitive::Tab)
            {
                CommonStyle::drawPrimitive(p, id, option);
                return;
            }

            auto r = option.rect;
            if (r.isEmpty())
            {
                return;
            }

            const auto& c        = colors(option);
            const auto  states   = option.states;
            const bool  selected = states.testFlag(State::Selected);
            const bool  hover    = states.testFlag(State::Hovered) && states.testFlag(State::Enabled);
            const auto  accent   = c.accent.color(states);
            const auto  tint     = mix(c.window, accent, hover ? 15 : 6);
            const auto  top      = [&](Color color, int height) {
                p.fillRect(Rect(r.x(), r.y(), r.width(), (std::min)(height, r.height())), color);
            };

            Decoration surface(Shape::rectangle());
            auto&      box = surface.box;
            switch (tabFace)
            {
                case TabFace::Raised:
                case TabFace::Luna:
                case TabFace::Sheet:
                case TabFace::Breeze:
                case TabFace::Fluent:
                {
                    const bool raised = tabFace == TabFace::Raised;
                    const bool luna   = tabFace == TabFace::Luna;
                    const bool breeze = tabFace == TabFace::Breeze;
                    const bool fluent = tabFace == TabFace::Fluent;
                    if (!selected && !breeze && !fluent)
                    {
                        r = r.adjusted(0, (std::min)(2, r.height() - 1), 0, 0);
                    }

                    const float radius = raised ? 1.f : fluent ? 7.f : 3.f;
                    box.shape          = Shape::rectangle({radius, radius, 0, 0});
                    box.background     = selected ? (luna ? c.field : c.panel) :
                                         hover    ? tint :
                                         breeze   ? mix(c.window, c.text, 15) :
                                                    c.window;
                    if (raised)
                    {
                        surface.fx.bevel.type  = Bevel::Raised;
                        surface.fx.bevel.width = 2;
                    }
                    else if (!breeze && !fluent)
                    {
                        box.border = Pen(luna ? mix(c.border, c.text, 15) : c.border, 1);
                        if (!selected)
                        {
                            surface.shade(r,
                                          {
                                              {0, c.panel},
                                              {1, mix(c.window, c.border, 18)}
                            });
                        }
                    }

                    p.drawBox(r, box);
                    if (selected && !fluent)
                    {
                        const int h   = (std::min)(r.height(), raised ? 2 : 1);
                        const int pad = (std::min)(h, r.width() / 2);
                        p.fillRect(Rect(r.x() + pad, r.bottom() - h, r.width() - 2 * pad, h), box.background);
                    }

                    if (luna && (selected || hover))
                    {
                        top(Color::fromRgb(0xffc73c), 3);
                    }
                    else if (breeze && selected)
                    {
                        top(accent, 3);
                    }

                    return;
                }

                case TabFace::Gloss:
                {
                    const auto fill = selected ? accent : hover ? tint : c.track;
                    box.shape       = Shape::rectangle({4, 4, 0, 0});
                    box.border      = Pen(mix(fill, c.text, 36), 1);
                    surface.shade(r,
                                  {
                                      {   0, mix(fill, c.field, 83)},
                                      {0.5f, mix(fill, c.field, 24)},
                                      {   1, mix(fill, c.field, 72)}
                    });

                    break;
                }

                case TabFace::Underline:
                case TabFace::Pill:
                {
                    if (hover)
                    {
                        p.fillRect(r, tint);
                    }

                    const bool  pill  = tabFace == TabFace::Pill;
                    const int   h     = (std::min)(r.height(), selected ? 3 : 1);
                    int         width = r.width();
                    const auto* label = styleOptionCast<TextOption>(option);
                    if (selected && pill && label)
                    {
                        width = (std::min)(width, (std::max)(h, labelSize(*label).width()));
                    }

                    box.background = selected ? accent : c.border;
                    box.shape      = Shape::rectangle({float(h), float(h), 0, 0});
                    r              = Rect(r.x() + (r.width() - width) / 2, r.bottom() - h, width, h);
                    break;
                }

                case TabFace::Outlined:
                    box.background = selected ? accent : hover ? tint : c.field;
                    box.border     = Pen(c.border, 2);
                    break;
                case TabFace::Glass:
                    box.background = alpha(c.text, selected ? 55 : hover ? 38 : 18);
                    box.border     = Pen(c.border, 1);
                    box.shape      = Shape::rectangle({4, 4, 0, 0});
                    break;
                case TabFace::Segmented:
                case TabFace::Inset:
                case TabFace::Flat:
                    if (!selected && !hover)
                    {
                        return;
                    }

                    r = r.adjusted(2, 2, -2, -2);
                    if (r.isEmpty())
                    {
                        return;
                    }

                    box.background = mix(c.window, c.text, hover ? 14 : 9);

                    box.shape = Shape::rectangle((std::min)(metric(Metric::Radius), float(r.height()) / 2));
                    if (tabFace == TabFace::Inset)
                    {
                        box.background = c.window;
                        surface.shadow(alpha(c.text, 100), {2, 2}, 4, true);
                        surface.shadow(alpha(Color::White, 210), {-2, -2}, 4, true);
                    }

                    else if (tabFace == TabFace::Flat)
                    {
                        box.background = mix(c.window, accent, selected ? 35 : 18);
                    }

                    break;
            }

            p.drawBox(r, box);
        }

    protected:
        Size    thumbSize;
        bool    pointed     = false;
        TabFace tabFace     = TabFace::Underline;
        bool    raisedTools = false;
        bool    classicTips = false;
    };

    class ThemedStyle : public BuiltInStyle
    {
    public:
        Size sizeFromContents(Control id, Size size, const StyleOption& option) const override
        {
            if (id == Control::ProgressBar && progressThickness > 0)
            {
                return {size.width(), progressThickness};
            }

            return BuiltInStyle::sizeFromContents(id, size, option);
        }

        Rect partRect(Control id, PartId part, const StyleOption& o) const override
        {
            auto r = BuiltInStyle::partRect(id, part, o);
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
            if ((id != Control::Button && id != Control::ToolButton) || option.rect.isEmpty())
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
                BuiltInStyle::drawPrimitive(p, id, option);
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
                    drawCheck(p, r, ink, option.states);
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

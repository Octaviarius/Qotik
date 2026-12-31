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
            pointed               = true;
            thumbSize             = {11, 20};
            classicTips           = true;
            tabFace               = detail::TabFace::Luna;
            neutral               = true;
            font                  = Font("Tahoma", 12);
            progressThickness     = 17;
            metrics.radius        = 3;
            metrics.indicatorSize = 15;
            metrics.minimumHeight = 23;
            metrics.padding       = 4;
            metrics.spacing       = 5;
            palette.window        = Color::fromRgb(0xece9d8);
            palette.panel         = Color::fromRgb(0xf7f6f1);
            palette.text = palette.caret = Color::Black;
            palette.muted                = Color::fromRgb(0x808080);
            palette.border               = Color::fromRgb(0x7f9db9);
            palette.track                = Color::fromRgb(0xf4f3ee);
            accent(Color::fromRgb(0x316ac5));
            palette.focus         = Color::fromRgb(0x74adeb);
            palette.textSelection = Color::fromRgb(0xb4cdf5);
        }

        Shape shape(Primitive key, Rect) const override
        {
            return Shape::rectangle(key == Primitive::Button ? 3.f : key == Primitive::Handle ? 2.f : 0.f);
        }

        float metric(Metric key) const override
        {
            return key == Metric::TrackWidth ? 4 : Style::metric(key);
        }

        void drawControl(Painter& p, Control id, const StyleOption& o) const override
        {
            if (o.rect.isEmpty())
            {
                return;
            }

            if (id == Control::ListView || id == Control::TreeView || id == Control::TableView)
            {
                drawPrimitive(p, Primitive::Field, o);
                return;
            }

            ThemedStyle::drawControl(p, id, o);
        }

        Color checkInk(const Palette& c, States st) const override
        {
            return st.testFlag(State::Enabled) ? Color::fromRgb(0x21a121) : c.muted;
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& o) const override
        {
            const auto r = o.rect;
            if (r.isEmpty())
            {
                return;
            }

            const auto& c        = colors(o);
            const auto* range    = styleOptionCast<SliderOption>(o);
            const bool  vertical = range && range->orientation == Orientation::Vertical;
            const auto* mark     = styleOptionCast<MarkOption>(o);
            if (id == Primitive::Arrow && mark
                && (mark->element == Primitive::Field || mark->element == Primitive::Button
                    || mark->element == Primitive::Indicator))
            {
                MarkOption arrow = *mark;
                if (mark->element == Primitive::Field)
                {
                    const int width = (std::min)(17, r.width());
                    arrow.rect      = Rect(r.right() - width, r.y(), width, r.height()).adjusted(2, 2, -2, -2);
                    if (arrow.rect.isEmpty())
                    {
                        return;
                    }

                    scrollFace(p, arrow.rect, c, o.states, false);
                }

                const Color ink = mark->element == Primitive::Indicator ? c.text : mix(c.accent.normal, c.text, 48);
                drawWindowsMark(p, arrow, c, o.states.testFlag(State::Enabled) ? ink : c.muted);

                return;
            }

            if ((id == Primitive::Button && mark && mark->element == Primitive::Button)
                || (id == Primitive::Handle && rangeOf(o, Control::ScrollBar)))
            {
                scrollFace(p, r, c, o.states, vertical);
                if (id == Primitive::Handle)
                {
                    grip(p, r, c, vertical);
                }

                return;
            }

            if (id == Primitive::Handle && rangeOf(o, Control::Slider))
            {
                const auto path = sliderPointer(r, range->orientation);
                Decoration knob(Shape::path(path));
                const bool enabled = o.states.testFlag(State::Enabled);
                const auto accent  = !enabled                          ? c.muted :
                                     o.states.testFlag(State::Hovered) ? Color::fromRgb(0xffbf55) :
                                                                         Color::fromRgb(0x71c750);
                knob.shade(r,
                           {
                               {   0,   accent},
                               {.12f,   accent},
                               {.15f,  c.field},
                               {.72f, c.window},
                               {.76f,   accent},
                               {   1,   accent}
                },
                           vertical);
                knob.box.border = Pen(enabled ? mix(c.border, c.text, 23) : c.border, 1);
                p.drawBox(r, knob.box);
                return;
            }

            if (id == Primitive::Progress && rangeOf(o, Control::Slider))
            {
                return;
            }

            if (id == Primitive::Progress && rangeOf(o, Control::ProgressBar))
            {
                const int  inset = (std::min)(2, (vertical ? r.width() : r.height()) / 4);
                const auto fill  = r.adjusted(inset, inset, -inset, -inset);
                if (fill.isEmpty())
                {
                    return;
                }

                const Color green = o.states.testFlag(State::Enabled) ? Color::fromRgb(0x2ccc37) : c.muted;
                Decoration  blocks(Shape::rectangle());
                blocks.shade(fill,
                             {
                                 {0, mix(green, c.field, 50)},
                                 {.46f, green},
                                 {.8f, green},
                                 {1, mix(green, c.text, 14)}
                },
                             vertical);
                p.drawBox(fill, blocks.box);
                const int length = vertical ? fill.height() : fill.width();
                const int step   = (std::max)(5, (vertical ? fill.width() : fill.height()) * 2 / 3);
                for (int pos = step - 1; pos < length; pos += step)
                {
                    p.fillRect(vertical ? Rect(fill.x(), fill.y() + pos, fill.width(), 1) :
                                          Rect(fill.x() + pos, fill.y(), 1, fill.height()),
                               c.field);
                }

                return;
            }

            ThemedStyle::drawPrimitive(p, id, o);
        }

        bool decorate(Primitive id, const StyleOption& o, Decoration& surface) const override
        {
            const auto& c       = colors(o);
            const auto  st      = o.states;
            const bool  enabled = st.testFlag(State::Enabled);
            auto&       box     = surface.box;
            switch (id)
            {
                case Primitive::Button:
                case Primitive::Handle:
                {
                    const bool down   = pressed(st);
                    const auto face   = mix(c.window, c.field, 61);
                    const auto bottom = mix(c.window, c.text, 15);
                    surface.shade(o.rect,
                                  {
                                      {   0, down ? bottom : c.field},
                                      {.16f,  down ? c.window : face},
                                      { .8f,                    face},
                                      {   1,    down ? face : bottom}
                    });

                    box.border = Pen(enabled ? Color::fromRgb(0x003c74) : c.border, 1);
                    if (enabled && id == Primitive::Button
                        && (st.testFlag(State::Hovered) || st.testFlag(State::Focused)))
                    {
                        const auto rim            = st.testFlag(State::Hovered) ? Color::fromRgb(0xffbf55) : c.focus;
                        surface.fx.outline.pen    = Pen(rim, 2);
                        surface.fx.outline.offset = -3;
                    }

                    return true;
                }

                case Primitive::Focus:
                {
                    const auto* mark = styleOptionCast<MarkOption>(o);
                    return mark && mark->element == Primitive::Button;
                }

                case Primitive::Indicator:
                case Primitive::Field:
                    box.background = enabled ? c.field : c.window;
                    box.border     = Pen(id == Primitive::Indicator ? mix(c.border, c.text, 24) : c.border, 1);
                    if (id == Primitive::Indicator)
                    {
                        surface.shadow(alpha(c.text, 62), {1, 1}, 3, true);
                    }

                    return true;
                case Primitive::Track:
                    box.background = c.track;
                    if (!rangeOf(o, Control::ScrollBar))
                    {
                        box.shape  = Shape::rectangle(2);
                        box.border = Pen(mix(c.window, c.text, 30), 1);
                        surface.shadow(alpha(c.text, 55), {1, 1}, 3, true);
                    }

                    return true;
                default:
                    return false;
            }
        }

    private:
        static void scrollFace(Painter& p, Rect r, const Palette& c, States states, bool vertical)
        {
            const Color    tint  = states.testFlag(State::Enabled) ? c.accent.normal : c.muted;
            const unsigned depth = pressed(states) ? 55 : states.testFlag(State::Hovered) ? 22 : 34;
            Decoration     face(Shape::rectangle(3));
            face.shade(r,
                       {
                           {   0, mix(c.field, tint, depth / 3)},
                           {.48f, mix(c.field, tint,     depth)},
                           {   1, mix(c.field, tint, depth + 6)}
            },
                       vertical);
            face.box.border        = Pen(mix(c.field, tint, 56), 1);
            face.fx.outline.pen    = Pen(alpha(c.field, 178), 1);
            face.fx.outline.offset = -2;
            p.drawBox(r, face.box);
        }

        static void grip(Painter& p, Rect r, const Palette& c, bool vertical)
        {
            const int size = (std::min)(r.width(), r.height());
            if (size < 9 || (vertical ? r.height() : r.width()) < 14)
            {
                return;
            }

            const auto center = r.center();
            const auto tint   = mix(c.accent.normal, c.field, 40);
            for (int i = -3; i <= 3; i += 2)
            {
                const int x = center.x() + (vertical ? -size / 4 : i);
                const int y = center.y() + (vertical ? i : -size / 4);
                const int w = vertical ? size / 2 : 1, h = vertical ? 1 : size / 2;
                p.fillRect(Rect(x, y, w, h), tint);
                p.fillRect(Rect(x + !vertical, y + vertical, w, h), c.field);
            }
        }
    };

    class AquaStyle final : public ThemedStyle
    {
    public:
        void drawPrimitive(Painter& p, Primitive id, const StyleOption& o) const override
        {
            if (rangeOf(o, Control::Slider))
            {
                if (id == Primitive::Progress)
                {
                    return;
                }

                if (id == Primitive::Handle && !o.rect.isEmpty())
                {
                    const auto path = sliderPointer(o.rect, styleOptionCast<SliderOption>(o)->orientation);
                    Decoration knob(Shape::path(path));
                    decorate(id, o, knob);
                    p.drawBox(o.rect, knob.box);
                    return;
                }
            }

            const auto* mark = styleOptionCast<MarkOption>(o);
            if (id != Primitive::Arrow || !mark || mark->element != Primitive::Field || o.rect.isEmpty())
            {
                ThemedStyle::drawPrimitive(p, id, o);
                return;
            }

            const auto  r     = o.rect;
            const auto& c     = colors(o);
            const int   width = (std::min)(r.width(), r.height() * 3 / 4);
            const Rect  end(r.right() - width, r.y(), width, r.height());
            if (end.isEmpty())
            {
                return;
            }

            Decoration cap(Shape::rectangle({0, 4, 4, 0}));
            decorate(Primitive::Handle, o, cap);
            p.drawBox(end, cap.box);
            MarkOption arrow = *mark;
            for (bool down : {false, true})
            {
                arrow.rect      = Rect(end.x(), end.y() + (down ? end.height() / 2 : 0), end.width(), end.height() / 2);
                arrow.direction = down ? Direction::Down : Direction::Up;
                drawWindowsMark(p, arrow, c, o.states.testFlag(State::Enabled) ? c.text : c.muted);
            }
        }

        AquaStyle()
        {
            pointed               = true;
            thumbSize             = {16, 19};
            classicTips           = true;
            tabFace               = detail::TabFace::Gloss;
            font                  = Font("Lucida Grande", 13);
            metrics.minimumHeight = 24;
            progressThickness     = 14;
            metrics.padding       = 5;
            neutral               = true;
            metrics.radius        = 5;
            metrics.indicatorSize = 15;
            palette.window        = Color::fromRgb(0xf0f0f0);
            palette.text = palette.caret = Color::fromRgb(0x091427);
            palette.border               = Color::fromRgb(0x8793a3);
            palette.track                = Color::fromRgb(0xd0d5da);
            accent(Color::fromRgb(0x57abfa));
            palette.selection = Color::fromRgb(0x3875d7);
            palette.focus     = Color::fromRgb(0x5ca7ed);
        }

        Color checkInk(const Palette& c, States st) const override
        {
            return st.testFlag(State::Enabled) ? c.text : c.muted;
        }

        Rect partRect(Control id, PartId part, const StyleOption& o) const override
        {
            auto        r     = ThemedStyle::partRect(id, part, o);
            const auto* range = styleOptionCast<SliderOption>(o);
            if (id != Control::ScrollBar || !range || r.isEmpty())
            {
                return r;
            }

            const auto end      = Style::partRect(id, StylePart::Increment, o);
            const bool vertical = range->orientation == Orientation::Vertical;
            if (part == StylePart::Decrement)
            {
                r = end;
            }

            if (part == StylePart::Decrement || part == StylePart::Track || part == StylePart::Handle)
            {
                r.translate(vertical ? 0 : -end.width(), vertical ? -end.height() : 0);
            }

            return r;
        }

        Shape shape(Primitive key, Rect r) const override
        {
            if (key == Primitive::Button)
            {
                return Shape::capsule();
            }

            if (key == Primitive::Field || key == Primitive::Indicator || key == Primitive::Progress
                || key == Primitive::Track)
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
                    const bool plain = (id == Primitive::Indicator && !st.testFlag(State::Checked)) || surface.embedded;
                    const auto ink   = plain ? c.track : mix(c.accent.color(st), c.field, pressed(st) ? 5 : 18);
                    const auto edge  = mix(ink, c.text, 42);
                    const auto gloss = mix(ink, c.field, pressed(st) ? 44 : 85);
                    const auto bottom = mix(ink, c.field, pressed(st) ? 24 : 67);
                    if (surface.embedded)
                    {
                        b.shape = Shape::rectangle(3);
                    }

                    const auto* range = styleOptionCast<SliderOption>(o);
                    surface.shade(o.rect,
                                  {
                                      {0, ink},
                                      {0.13f, gloss},
                                      {0.47f, mix(ink, c.field, 38)},
                                      {0.51f, mix(ink, c.field, 15)},
                                      {0.86f, bottom},
                                      {1, ink}
                    },
                                  range && range->orientation == Orientation::Vertical);

                    b.border = Pen(edge, 1);
                    if (id == Primitive::Button)
                    {
                        surface.shadow(alpha(c.text, 85), {0, 2}, 4, pressed(st));
                    }

                    return true;
                }

                case Primitive::Field:
                case Primitive::Track:
                    b.background = id == Primitive::Field ? c.field : mix(c.field, c.track, 26);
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

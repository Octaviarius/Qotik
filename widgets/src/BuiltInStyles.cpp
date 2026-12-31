#include "AndroidStyles.h"
#include "Brutalism.h"
#include "DepthStyles.h"
#include "DesktopStyles.h"
#include "FlatStyle.h"
#include "GlossStyles.h"
#include "StyleDrawing.h"
#include "StyleFactories.h"
#include "Theme.h"

#include <algorithm>
#include <cstdint>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>

namespace qotik
{
namespace detail
{
    // Each Fusion primitive has a fixed radius and fill recipe. Store the
    // resolved colors and stroke width, never pointers to widgets or palettes.
    struct RasterTiles
    {
        enum class Kind : std::uint8_t
        {
            Button,
            Field
        };

        struct Face
        {
            Color base;
            Color rim;
            Color edge;
            float width;

            bool operator==(const Face& other) const noexcept
            {
                return base == other.base && rim == other.rim && edge == other.edge && width == other.width;
            }
        };

        struct Tile
        {
            PointF                               origin;
            Size                                 extent;
            Color                                background;
            Face                                 face;
            Kind                                 kind;
            bool                                 attempted;
            std::shared_ptr<Painter::RasterTile> image;
        };

        // Keep at most 1 MiB of native pixels per destination. A key alone
        // does not retain a bitmap or a software rendering surface.
        static constexpr int         pixelBudget = 262144;
        static constexpr std::size_t capacity    = 64;

        std::vector<Tile> entries;
        int               pixels = 0;
        std::size_t       next   = 0;

        template <class Draw>
        static void draw(Painter& painter, Rect r, Kind kind, Face face, Draw render)
        {
            Color background;
            auto* storage = !r.isEmpty() && r.topLeft() == Point() && r.width() <= 32768 / r.height() ?
                                painter.rasterTiles(r, background) :
                                nullptr;
            if (!storage)
            {
                render(painter);
                return;
            }

            if (!*storage)
            {
                *storage = std::make_shared<RasterTiles>();
            }

            const auto origin   = painter.origin();
            auto&      cache    = **storage;
            const auto sameFace = [&](const Tile& entry) {
                return entry.kind == kind && entry.extent == r.size() && entry.background == background
                    && entry.face == face;
            };

            Tile* tile = nullptr;
            for (auto& entry : cache.entries)
            {
                if (entry.origin == origin && sameFace(entry))
                {
                    tile = &entry;
                    break;
                }
            }

            bool repeated = tile != nullptr;
            if (!tile)
            {
                // Predict reuse from another occurrence of this appearance, but never
                // share pixels across positions. Under churn, require an exact repeat.
                repeated = cache.entries.size() < capacity
                        && std::any_of(cache.entries.begin(), cache.entries.end(), sameFace);
                Tile fresh {origin, r.size(), background, face, kind, false, nullptr};
                if (cache.entries.size() < capacity)
                {
                    cache.entries.push_back(std::move(fresh));
                    tile = &cache.entries.back();
                }
                else
                {
                    tile = &cache.entries[cache.next];
                    if (tile->image)
                    {
                        cache.pixels -= tile->extent.width() * tile->extent.height();
                    }

                    *tile      = std::move(fresh);
                    cache.next = (cache.next + 1) % capacity;
                }
            }

            if (tile->image)
            {
                painter.drawTile(RectF(r), *tile->image);
                return;
            }

            render(painter);
            const int area = r.width() * r.height();
            if (repeated && !tile->attempted && area <= pixelBudget - cache.pixels)
            {
                tile->attempted = true;
                tile->image     = painter.captureTile();
                if (tile->image)
                {
                    cache.pixels += area;
                }
            }
        }
    };
} // namespace detail

namespace
{
    using detail::mix;
    using detail::pressed;

    // Classic and Fusion use neutral button faces and unfilled check boxes.
    class BeveledStyle : public detail::BuiltInStyle
    {
    public:
        Color buttonInk(const Palette& c, States states) const override
        {
            return states.testFlag(State::Enabled) ? c.text : c.muted;
        }

        void drawControl(Painter& p, Control id, const StyleOption& option) const override
        {
            if (id == Control::ListView || id == Control::TableView || id == Control::TreeView)
            {
                drawPrimitive(p, Primitive::Field, option);
                return;
            }

            BuiltInStyle::drawControl(p, id, option);
        }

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
            const auto* markOption = styleOptionCast<MarkOption>(option);
            if (id == Primitive::Arrow && markOption && markOption->element == Primitive::Field)
            {
                detail::drawWindowsMark(p, *markOption, colors(option), buttonInk(colors(option), option.states));
                return;
            }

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
                                      option.states.testFlag(State::Enabled) ? palette.text : palette.muted,
                                      option.states);
                }

                return;
            }

            BuiltInStyle::drawPrimitive(p, id, option);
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
            pointed               = true;
            thumbSize             = {11, 20};
            classicTips           = true;
            raisedTools           = true;
            tabFace               = detail::TabFace::Raised;
            font                  = Font("Microsoft Sans Serif", 12);
            metrics.minimumHeight = 23;
            metrics.spacing       = 5;
            metrics.padding       = 4;
            palette.window = palette.panel = Color::fromRgb(0xc0c0c0);
            palette.text                   = Color::Black;
            palette.border                 = Color::fromRgb(0x858585);
            palette.track                  = Color::fromRgb(0xeeeeee);
            palette.accent.normal = palette.selection = Color::fromRgb(0x000080);
            palette.accent.hovered = palette.accent.pressed = palette.accent.normal;
            palette.focus                                   = palette.text;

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
                case Primitive::Popup:
                    p.fillRect(r, palette.window);
                    return;
                case Primitive::Arrow:
                {
                    const auto* mark = styleOptionCast<MarkOption>(option);
                    if (!mark || mark->element == Primitive::Panel)
                    {
                        BeveledStyle::drawPrimitive(p, id, option);
                        return;
                    }

                    MarkOption arrow = *mark;
                    if (mark->element == Primitive::Field)
                    {
                        const int width = (std::min)(19, r.width());
                        arrow.rect      = Rect(r.right() - width, r.y(), width, r.height()).adjusted(2, 2, -2, -2);
                        if (arrow.rect.isEmpty())
                        {
                            return;
                        }

                        bevel(p, arrow.rect, palette, palette.panel, pressed(states));
                    }

                    detail::drawWindowsMark(p, arrow, palette, buttonInk(palette, states));
                    return;
                }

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
                    if (detail::rangeOf(option, Control::Slider))
                    {
                        return;
                    }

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
                    if (detail::rangeOf(option, Control::Slider))
                    {
                        const auto path = detail::sliderPointer(r, styleOptionCast<SliderOption>(option)->orientation);
                        detail::Decoration knob(Shape::path(path));
                        knob.box.background = palette.panel;
                        knob.fx.bevel.type  = pressed(states) ? Bevel::Sunken : Bevel::Raised;
                        knob.fx.bevel.width = 2;
                        p.drawBox(r, knob.box);
                        return;
                    }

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
            const auto shadow = mix(palette.border, Color::Black, 87);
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
        void drawControl(Painter& p, Control id, const StyleOption& o) const override
        {
            const auto* field = styleOptionCast<FieldOption>(o);
            if (id == Control::ComboBox && field && !o.rect.isEmpty())
            {
                drawPrimitive(p, Primitive::Button, o);
                detail::drawDropDown(*this, p, *field);
                return;
            }

            BeveledStyle::drawControl(p, id, o);
        }

        FusionStyle()
        {
            classicTips           = true;
            raisedTools           = true;
            tabFace               = detail::TabFace::Sheet;
            font                  = Font("Segoe UI", 13);
            metrics.minimumHeight = 25;
            metrics.padding       = 5;
            palette.track         = Color::fromRgb(0xe4e4e4);
            palette.window        = Color::fromRgb(0xefefef);
            palette.panel         = Color::fromRgb(0xf6f6f6);
            palette.text          = Color::fromRgb(0x242424);
            palette.border        = Color::fromRgb(0xbcbcbc);
            palette.accent.normal = palette.selection = Color::fromRgb(0x308cc6);
            palette.focus                             = palette.accent.normal;
            palette.accent.hovered                    = mix(palette.focus, Color::White, 10);
            palette.accent.pressed                    = mix(palette.focus, Color::Black, 15);

            metrics.radius        = 3;
            metrics.indicatorSize = 16;
        }

        Shape shape(Primitive key, Rect) const override
        {
            return Shape::rectangle(key == Primitive::Button ? 3.f : key == Primitive::Handle ? 2.f : 1.f);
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

                    Box radio;
                    radio.shape      = Shape::ellipse();
                    radio.background = palette.field;
                    radio.border     = Pen(palette.border, 1);
                    p.drawBox(r, radio);
                    if (states.testFlag(State::Checked))
                    {
                        radio.background = states.testFlag(State::Enabled) ? palette.text : palette.muted;
                        radio.border     = Pen(Color::Transparent, 0);
                        const int gap    = (std::min)(r.width(), r.height()) / 4;
                        p.drawBox(r.adjusted(gap, gap, -gap, -gap), radio);
                    }

                    return;
                }

                case Primitive::Track:
                case Primitive::Progress:
                {
                    const bool filled = id == Primitive::Progress;
                    const bool gauge  = detail::rangeOf(option, Control::ProgressBar);
                    const auto base   = filled ? palette.accent.color(states) : gauge ? palette.field : palette.track;
                    detail::Decoration bar(shape(id, r));
                    const auto*        range    = styleOptionCast<SliderOption>(option);
                    const bool         vertical = range && range->orientation == Orientation::Vertical;
                    if (gauge && !filled)
                    {
                        bar.box.background = base;
                    }
                    else
                    {
                        bar.shade(r,
                                  {
                                      {0, mix(base, filled ? Color::White : Color::Black, filled ? 18 : 8)},
                                      {1, base}
                        },
                                  vertical);
                    }

                    bar.box.border = Pen(filled ? mix(base, Color::Black, 18) : palette.border, 1);
                    p.drawBox(r, bar.box);
                    return;
                }

                case Primitive::Handle:
                case Primitive::Button:
                {
                    const auto base   = states.testFlag(State::Focused) ?
                                            mix(face(states, palette), palette.accent.color(states), 12) :
                                            face(states, palette);
                    const auto border = edge(states, palette);
                    const auto width  = metric(Metric::BorderWidth);
                    const bool down   = pressed(states);
                    const auto rim    = mix(base, down ? Color::Black : Color::White, 30);
                    const auto draw   = [&](Painter& target) {
                        const auto path = outline(id, r);
                        if (down)
                        {
                            target.fillPath(path, mix(palette.window, palette.text, 10));
                        }
                        else
                        {
                            const Gradient shade = {
                                {                               0,                  float(r.top())},
                                {                               0,               float(r.bottom())},
                                0,
                                {{0, mix(base, Color::White, 82)}, {1, mix(base, Color::Black, 2)}}
                            };

                            target.fillPath(path, shade);
                        }

                        target.strokePathInside(path, Pen(rim, 2 * width));
                        target.strokePathInside(path, Pen(border, width));
                    };

                    if (id == Primitive::Button && !down)
                    {
                        detail::RasterTiles::draw(p,
                                                  r,
                                                  detail::RasterTiles::Kind::Button,
                                                  {base, rim, border, width},
                                                  draw);
                    }
                    else
                    {
                        draw(p);
                    }

                    return;
                }

                case Primitive::Field:
                {
                    const auto  fill  = pressed(states) ? palette.track : palette.field;
                    const auto  width = metric(Metric::BorderWidth);
                    const auto  field = shape(id, r);
                    const RectF bounds(r);
                    const auto  clip = p.clipRect();
                    const auto  t    = p.transform();

                    // Inside a Fusion field only the solid face contributes. Leave one pixel
                    // for antialiasing beyond both the rounded corners and the wider inner stroke.
                    const float inset = (std::max)(field.radii(bounds).topLeft, 2 * width) + 1;
                    if (fill.alpha() == 255 && t.a == 1 && t.d == 1 && t.b == 0 && t.c == 0
                        && clip.left() >= bounds.left() + inset && clip.top() >= bounds.top() + inset
                        && clip.right() <= bounds.right() - inset && clip.bottom() <= bounds.bottom() - inset)
                    {
                        p.fillRect(bounds, fill);
                        return;
                    }

                    const auto border = edge(states, palette);
                    const auto draw   = [&](Painter& target) {
                        const auto path = field.outline(bounds);
                        target.fillPath(path, fill);
                        target.strokePathInside(path, Pen(palette.window, 2 * width));
                        target.strokePathInside(path, Pen(border, width));
                    };

                    detail::RasterTiles::draw(p,
                                              r,
                                              detail::RasterTiles::Kind::Field,
                                              {fill, palette.window, border, width},
                                              draw);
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
                       mix(palette.border, palette.text, 8);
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
        {         "Aqua",       makeStyle<detail::AquaStyle>},
        {    "Brutalism",  makeStyle<detail::BrutalismStyle>},
        {      "Classic",            makeStyle<ClassicStyle>},
        {         "Flat",       makeStyle<detail::FlatStyle>},
        {       "Fluent",     makeStyle<detail::FluentStyle>},
        {       "Fusion",             makeStyle<FusionStyle>},
        {"GNOME Adwaita",    makeStyle<detail::AdwaitaStyle>},
        {"Glassmorphism",      makeStyle<detail::GlassStyle>},
        {    "Holo Dark",       makeStyle<detail::HoloStyle>},
        {   "KDE Breeze",     makeStyle<detail::BreezeStyle>},
        {   "Material 3",   makeStyle<detail::MaterialStyle>},
        {  "Neumorphism", makeStyle<detail::NeumorphicStyle>},
        {      "XP Luna",       makeStyle<detail::LunaStyle>}
    };
}
} // namespace qotik

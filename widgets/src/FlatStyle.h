#pragma once
#include "Theme.h"

namespace qotik
{
namespace detail
{
    class FlatStyle final : public ThemedStyle
    {
    public:
        FlatStyle()
        {
            raisedTools    = true;
            tabFace        = detail::TabFace::Flat;
            palette.window = Color::White;
            palette.text = palette.caret = Color::fromRgb(0x34495e);
            palette.track                = Color::fromRgb(0xecf0f1);
            palette.border               = Color::fromRgb(0xbdc3c7);
            palette.muted                = Color::fromRgb(0x95a5a6);
            accent(Color::fromRgb(0x1abc9c));
            palette.accent.hovered  = Color::fromRgb(0x48c9b0);
            palette.accent.pressed  = Color::fromRgb(0x16a085);
            palette.accent.disabled = palette.border;
            palette.focus           = Color::fromRgb(0x2980b9);
            progressThickness       = 10;
            scrollThickness         = 8;
            font                    = Font("Lato", 15);
        }

        void drawControl(Painter& p, Control id, const StyleOption& o) const override
        {
            const auto* field = styleOptionCast<FieldOption>(o);
            if (id == Control::ComboBox && field && !o.rect.isEmpty())
            {
                drawPrimitive(p, Primitive::Button, o);
                drawDropDown(*this, p, *field, TextRole::OnAccent);
                return;
            }

            const auto* text = styleOptionCast<TextOption>(o);
            if (text && (id == Control::MenuItem || id == Control::ToolTip))
            {
                auto colorsForMenu   = colors(o);
                colorsForMenu.field  = colorsForMenu.text;
                colorsForMenu.text   = colorsForMenu.onAccent;
                colorsForMenu.border = colorsForMenu.field;
                auto label           = *text;
                label.palette        = &colorsForMenu;
                ThemedStyle::drawControl(p, id, label);
                return;
            }

            ThemedStyle::drawControl(p, id, o);
        }

        void drawPrimitive(Painter& p, Primitive id, const StyleOption& o) const override
        {
            const auto& c    = colors(o);
            const auto* mark = styleOptionCast<MarkOption>(o);
            if (id == Primitive::MenuBar || (id == Primitive::Popup && !styleOptionCast<TextOption>(o)))
            {
                p.fillRect(o.rect, c.text);
                return;
            }

            if (id == Primitive::Arrow && mark && mark->element == Primitive::Field && !o.rect.isEmpty())
            {
                auto r = o.rect;
                p.fillRect(Rect(r.x(), r.y(), 1, r.height()), mix(c.accent.color(o.states), c.text, 25));
                drawWindowsMark(p, *mark, c, c.onAccent);
                return;
            }

            if (id == Primitive::Arrow && mark && mark->element == Primitive::MenuBar)
            {
                auto ink      = c;
                ink.text      = c.onAccent;
                auto arrow    = *mark;
                arrow.palette = &ink;
                ThemedStyle::drawPrimitive(p, id, arrow);
                return;
            }

            ThemedStyle::drawPrimitive(p, id, o);
        }

        bool decorate(Primitive id, const StyleOption& o, Decoration& surface) const override
        {
            if (id != Primitive::Field && id != Primitive::Handle)
            {
                return false;
            }

            const auto& c   = colors(o);
            auto&       box = surface.box;
            if (id == Primitive::Handle)
            {
                box.background = mix(c.accent.color(o.states), c.text, 20);
            }
            else
            {
                box.background = c.field;
                box.border     = Pen(o.states.testFlag(State::Focused) ? c.accent.normal : c.border, 2);
            }

            return true;
        }
    };
} // namespace detail
} // namespace qotik

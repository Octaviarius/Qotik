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

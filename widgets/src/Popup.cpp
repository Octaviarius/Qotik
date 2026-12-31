#include <qotik/widgets/Popup.h>

namespace qotik
{
Rect Popup::place(Rect anchor, Size extent, Size client, int step)
{
    if (step <= 0 || extent.isEmpty() || client.isEmpty())
    {
        return {};
    }

    const int  width  = (std::min)(extent.width(), client.width());
    const int  left   = (std::max)(0, (std::min)(anchor.left(), client.width() - width));
    const int  top    = (std::max)(0, (std::min)(anchor.top(), client.height()));
    const int  bottom = (std::max)(0, (std::min)(anchor.bottom(), client.height()));
    const int  below  = client.height() - bottom;
    const bool up     = below < extent.height() && top > below;
    const int  height = (std::min)(extent.height(), up ? top : below) / step * step;
    return {left, up ? top - height : bottom, width, height};
}

bool Popup::open(Rect anchor, Size extent)
{
    auto* host = window();
    if (!host || !isEnabled() || !parent()->isVisible())
    {
        return false;
    }

    const auto area = place(anchor, extent, host->size());
    if (area.isEmpty())
    {
        return false;
    }

    setGeometry({parent()->mapFromWindow(area.topLeft()), area.size()});
    setVisible(true);
    setFocus();
    if (!hasFocus())
    {
        setVisible(false);
    }

    host->update();
    return hasFocus();
}

void Popup::paintPopup(Painter& painter)
{
    StyleOption o;
    initStyleOption(o);
    o.rect = popupRect();
    style().drawPrimitive(painter, Primitive::Popup, o);
}

void Popup::focusOutEvent()
{
    setVisible(false);
    if (window())
    {
        window()->update();
    }

    dismissed();
}

Popup::Popup(Widget* owner)
    : Widget(owner)
{
    m_overlay = true;
    setVisible(false);
    setFocusable(true);
}

Popup::~Popup() = default;
} // namespace qotik

#include <qotik/gui/Painter.h>
#include <qotik/widgets/ItemDelegate.h>
namespace qotik
{
void ItemDelegate::paint(Painter& p, Rect area, const Style& s, States flags, ModelIndex index) const
{
    const bool selected = flags.testFlag(State::Selected);
    if (selected)
    {
        p.fillRect(area, s.palette.accent.normal);
    }

    s.drawText(p,
               area.adjusted(s.metrics.padding, 0, -s.metrics.padding, 0),
               flags,
               index.model->data(index),
               Alignment::Left,
               selected ? TextRole::OnAccent : TextRole::Normal);
    if (selected)
    {
        s.drawFocus(p, area, flags, Primitive::Panel);
    }
}

ItemDelegate::ItemDelegate() = default;

ItemDelegate::~ItemDelegate() = default;
} // namespace qotik

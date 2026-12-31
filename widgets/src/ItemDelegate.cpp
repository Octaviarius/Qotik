#include <qotik/gui/Painter.h>
#include <qotik/widgets/ItemDelegate.h>
namespace qotik
{

void ItemDelegate::paint(Painter& p, const Style& style, const StyleContext& context, ModelIndex index) const
{
    const auto text = index.model->data(index);
    TextOption option(context);
    option.text = &text;
    style.drawControl(p, Control::Item, option);
}

ItemDelegate::ItemDelegate() = default;

ItemDelegate::~ItemDelegate() = default;
} // namespace qotik

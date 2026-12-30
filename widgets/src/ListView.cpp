#include <qotik/widgets/ListView.h>

namespace qotik
{
bool ListView::setRootIndex(ModelIndex parent)
{
    if (parent != ModelIndex()
        && (!model() || parent.model != model() || parent.column != 0
            || model()->index(parent.row, 0, model()->parent(parent)) != parent))
    {
        return false;
    }

    root = parent;
    ItemView::refresh(true);
    return true;
}

void ListView::refresh(bool reset)
{
    if (reset)
    {
        root = {};
    }

    ItemView::refresh(reset);
}

void ListView::textInputEvent(const std::string& text)
{
    if (text.empty())
    {
        return;
    }

    const int count = rowCount();
    int       row   = currentIndex().row;
    for (int i = 0; i < count; ++i)
    {
        row        = (row + 1) % count;
        auto index = cell(row, 0);
        if (model()->data(index).compare(0, text.size(), text) == 0)
        {
            setCurrentIndex(index);
            return;
        }
    }
}

ListView::ListView(Widget* parent)
    : ItemView(parent)
{
}

ListView::~ListView() = default;
} // namespace qotik

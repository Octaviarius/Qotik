#include <qotik/widgets/Layout.h>
#include <qotik/widgets/Widget.h>
#include <stdexcept>
namespace qotik
{
namespace
{
    std::vector<Widget*> itemsFor(const Widget& parent, bool hidden)
    {
        std::vector<Widget*> result;
        for (auto* child : parent.children())
        {
            if ((hidden || !child->isHidden()) && !child->isOverlay())
            {
                result.push_back(child);
            }
        }

        return result;
    }
} // namespace
Layout::Layout(Margins m)
    : m_margins(m)
{
    if (m.left() < 0 || m.right() < 0 || m.top() < 0 || m.bottom() < 0)
    {
        throw std::invalid_argument("Negative margins");
    }
}

Layout::~Layout() = default;
Size Layout::sizeHint(const Widget& parent) const
{
    const auto s = measure(itemsFor(parent, includesHidden()));
    return s + Size(m_margins.left() + m_margins.right(), m_margins.top() + m_margins.bottom());
}

void Layout::apply(Widget& parent) const
{
    const auto r = parent.rect().marginsRemoved(m_margins);
    arrange(itemsFor(parent, includesHidden()),
            {
                r.topLeft(),
                {(std::max)(0, r.width()), (std::max)(0, r.height())}
    });
}

void Layout::place(Widget& child, Rect cell)
{
    const auto& policy = child.sizePolicy();
    auto        size   = policy.bounded(cell.size());
    if (policy.horizontal == Policy::Fixed)
    {
        size.setWidth(child.preferredSize().width());
    }

    if (policy.vertical == Policy::Fixed)
    {
        size.setHeight(child.preferredSize().height());
    }

    child.setGeometry({cell.topLeft(), size});
}
} // namespace qotik

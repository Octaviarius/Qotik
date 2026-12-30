#include <algorithm>
#include <qotik/widgets/Widget.h>
#include <stdexcept>

namespace qotik
{
Widget::Widget(Widget* parent)
{
    if (!widgetsAvailable())
    {
        throw std::logic_error("Widgets requires an application on this thread");
    }

    setParent(parent);
}

Widget::~Widget()
{
    detach();
    while (!m_children.empty())
    {
        auto* child = m_children.back();
        m_children.pop_back();
        child->m_parent = nullptr;
        delete child;
    }
}

void Widget::detach() noexcept
{
    if (m_parent)
    {
        auto& list = m_parent->m_children;
        list.erase(std::find(list.begin(), list.end(), this));
        m_parent = nullptr;
    }
}

void Widget::setParent(Widget* parent)
{
    if (m_parent == parent)
    {
        return;
    }

    for (auto* p = parent; p; p = p->m_parent)
    {
        if (p == this)
        {
            throw std::invalid_argument("Widget parent cycle");
        }
    }

    if (parent)
    {
        parent->m_children.push_back(this);
    }

    detach();
    m_parent = parent;
}
} // namespace qotik

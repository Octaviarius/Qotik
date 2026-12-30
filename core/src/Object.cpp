#include <algorithm>
#include <qotik/core/Object.h>
#include <qotik/core/Signal.h>

namespace qotik
{
struct Object::Metadata
{
    std::string               name;
    std::unique_ptr<Signal<>> destroyed;
};

Object::Object(EventLoop& loop)
    : m_route(std::make_shared<Route>(loop))
{
}

Object::~Object()
{
    if (m_metadata && m_metadata->destroyed)
    {
        try
        {
            (*m_metadata->destroyed)();
        }
        catch (...)
        {
            // A notification must never escape a destructor.
        }
    }
}

std::string Object::objectName() const
{
    std::lock_guard<std::mutex> lock(m_route->mutex);

    return m_metadata ? m_metadata->name : std::string();
}

void Object::setObjectName(std::string name)
{
    std::lock_guard<std::mutex> lock(m_route->mutex);

    if (!m_metadata)
    {
        m_metadata.reset(new Metadata);
    }

    m_metadata->name = std::move(name);
}

Signal<>& Object::destroyed()
{
    std::lock_guard<std::mutex> lock(m_route->mutex);

    if (!m_metadata)
    {
        m_metadata.reset(new Metadata);
    }

    if (!m_metadata->destroyed)
    {
        m_metadata->destroyed.reset(new Signal<>);
    }

    return *m_metadata->destroyed;
}

std::mutex& Object::treeMutex()
{
    static std::mutex mutex;
    return mutex;
}

bool Object::setParent(const std::shared_ptr<Object>& owner)
{
    // Keep temporary strong references until all hierarchy locks have gone.
    auto                                 self = shared_from_this();
    std::shared_ptr<Object>              previous;
    std::vector<std::shared_ptr<Object>> ancestors;
    std::lock_guard<std::mutex>          tree(treeMutex());

    if (m_family)
    {
        previous = m_family->parent.lock();
    }

    if (previous == owner)
    {
        return true;
    }

    if (owner)
    {
        for (auto node = owner; node; node = node->m_family ? node->m_family->parent.lock() : nullptr)
        {
            if (node.get() == this)
            {
                return false;
            }

            ancestors.push_back(node);
        }

        const bool                  childFirst = std::less<Object*>()(this, owner.get());
        std::lock_guard<std::mutex> first((childFirst ? this : owner.get())->m_route->mutex);
        std::lock_guard<std::mutex> second((childFirst ? owner.get() : this)->m_route->mutex);

        if (m_route->loop.m_state.lock() != owner->m_route->loop.m_state.lock() || m_route->loop.isStopped())
        {
            return false;
        }

        if (!m_family)
        {
            m_family.reset(new Family);
        }

        if (!owner->m_family)
        {
            owner->m_family.reset(new Family);
        }

        owner->m_family->children.push_back(self);
    }

    if (previous)
    {
        auto& siblings = previous->m_family->children;
        siblings.erase(std::find(siblings.begin(), siblings.end(), self));
    }

    m_family->parent = owner;
    return true;
}

std::shared_ptr<Object> Object::parent() const
{
    std::lock_guard<std::mutex> tree(treeMutex());

    return m_family ? m_family->parent.lock() : nullptr;
}

std::vector<std::shared_ptr<Object>> Object::children() const
{
    std::lock_guard<std::mutex> tree(treeMutex());

    return m_family ? m_family->children : std::vector<std::shared_ptr<Object>>();
}

bool Object::deleteLater()
{
    auto self = shared_from_this();

    return enqueue(m_route, [self] { self->setParent(nullptr); });
}
} // namespace qotik

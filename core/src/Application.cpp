#include <atomic>
#include <cstring>
#include <qotik/core/Application.h>
#include <qotik/core/Module.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace qotik
{
namespace
{
    using detail::ModuleRegistration;

    ModuleRegistration* registrations = nullptr;
    std::atomic_flag    modulesActive = ATOMIC_FLAG_INIT;
} // namespace

bool detail::registerModule(ModuleRegistration& entry) noexcept
{
    entry.next    = registrations;
    registrations = &entry;
    return true;
}

struct Application::Modules
{
    enum class State
    {
        Pending,
        Visiting,
        Ordered
    };

    struct Entry
    {
        const ModuleRegistration* module;
        State                     state;
    };

    explicit Modules(EventLoop& loop)
        : loop(loop)
    {
        // shutdown() has no application argument and operates on process-wide resources.
        if (modulesActive.test_and_set())
        {
            throw std::logic_error("Application modules are already in use");
        }
    }

    ~Modules() noexcept
    {
        loop.stop();

        while (active)
        {
            order[--active]->shutdown();
        }

        modulesActive.clear();
    }

    static Entry* find(std::vector<Entry>& entries, const char* name)
    {
        for (auto& entry : entries)
        {
            if (std::strcmp(entry.module->name, name) == 0)
            {
                return &entry;
            }
        }

        return nullptr;
    }

    void visit(std::vector<Entry>& entries, Entry& entry)
    {
        if (entry.state == State::Ordered)
        {
            return;
        }

        if (entry.state == State::Visiting)
        {
            throw std::logic_error(std::string("Cyclic dependency at module ") + entry.module->name);
        }

        entry.state = State::Visiting;

        for (auto name = entry.module->dependencies; *name; ++name)
        {
            auto* dependency = find(entries, *name);

            if (!dependency)
            {
                throw std::logic_error(std::string("Module ") + entry.module->name + " requires missing module "
                                       + *name);
            }

            visit(entries, *dependency);
        }

        order.push_back(entry.module);
        entry.state = State::Ordered;
    }

    void resolve()
    {
        std::vector<Entry> entries;

        for (auto* module = registrations; module; module = module->next)
        {
            if (find(entries, module->name))
            {
                throw std::logic_error(std::string("Duplicate module ") + module->name);
            }

            entries.push_back({module, State::Pending});
        }

        order.reserve(entries.size());

        for (auto& entry : entries)
        {
            visit(entries, entry);
        }
    }

    EventLoop&                             loop;
    std::vector<const ModuleRegistration*> order;
    std::size_t                            active = 0;
};

Application::Application()
{
    if (!registrations)
    {
        return;
    }

    m_modules.reset(new Modules(m_loop));
    m_modules->resolve();

    for (auto* module : m_modules->order)
    {
        module->startup(*this);
        ++m_modules->active;
    }
}

Application::~Application() noexcept = default;
} // namespace qotik

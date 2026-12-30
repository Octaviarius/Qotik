#include "modules/Root.h"

#include <memory>
#include <qotik/core/Application.h>
#include <stdexcept>
#include <string>

QOTIK_DECLARE_MODULE(Dependent)

namespace
{
bool               failStartup = true;
std::weak_ptr<int> pending;

void startup(qotik::Application& app)
{
    if (test::stage != 1)
    {
        throw std::logic_error("Root must start first");
    }

    auto token = std::make_shared<int>(0);
    pending    = token;
    app.eventLoop().post([token] { ++*token; });

    if (failStartup)
    {
        throw std::runtime_error("Startup failed");
    }

    test::stage = 2;
}

void shutdown() noexcept
{
    test::stage = test::stage == 2 && pending.expired() ? 1 : -1;
}
} // namespace

QOTIK_MODULE(Dependent, "Root", "Provider")

namespace
{
bool checkRollback()
{
    try
    {
        qotik::Application app;
    }
    catch (const std::runtime_error& error)
    {
        return std::string(error.what()) == "Startup failed" && pending.expired() && test::stage == 0;
    }

    return false;
}

bool checkLifecycle()
{
    failStartup = false;

    {
        qotik::Application app;

        try
        {
            qotik::Application other;
            return false;
        }
        catch (const std::logic_error&)
        {
        }

        // The imported provider posted first and already shut down once on rollback.
        if (app.exec() != 18 || test::stage != 2)
        {
            return false;
        }
    }

    if (test::stage != 0)
    {
        return false;
    }

    // Destruction without exec() must also cancel pending work before shutdown.
    {
        qotik::Application app;
    }

    return test::stage == 0 && pending.expired();
}

bool rejects(const char* reason)
{
    try
    {
        qotik::Application app;
    }
    catch (const std::logic_error& error)
    {
        return std::string(error.what()).find(reason) != std::string::npos && test::stage == 0;
    }

    return false;
}

bool checkInvalidGraphs()
{
    // Inject invalid records only after all valid runs, without exporting duplicate symbols.
    static const char*                       dependencies[] = {"Missing", nullptr};
    static qotik::detail::ModuleRegistration entry          = {"Broken", dependencies, startup, shutdown, nullptr};
    qotik::detail::registerModule(entry);

    if (!rejects("missing module Missing"))
    {
        return false;
    }

    static const char* const                 backEdge[] = {"Broken", nullptr};
    static qotik::detail::ModuleRegistration other      = {"Other", backEdge, startup, shutdown, nullptr};
    qotik::detail::registerModule(other);
    dependencies[0] = "Other";

    if (!rejects("Cyclic"))
    {
        return false;
    }

    other.name = "Broken";
    return rejects("Duplicate");
}
} // namespace

int main()
{
    if (!checkRollback())
    {
        return 1;
    }

    if (!checkLifecycle())
    {
        return 2;
    }

    return checkInvalidGraphs() ? 0 : 3;
}

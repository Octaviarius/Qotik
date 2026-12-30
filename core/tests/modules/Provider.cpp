#include "Provider.h"

#include <qotik/core/Application.h>

namespace
{
int runs = 0;

void startup(qotik::Application& app)
{
    app.eventLoop().post([&app] { app.quit(17 + runs); });
}

void shutdown() noexcept
{
    ++runs;
}
} // namespace

QOTIK_MODULE(Provider)

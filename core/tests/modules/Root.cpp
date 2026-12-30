#include "Root.h"

#include <qotik/core/Application.h>

namespace test
{
int stage = 0;
} // namespace test

static void startup(qotik::Application& app)
{
    test::stage = test::stage == 0 ? 1 : -1;
    app.eventLoop().post([&app] { app.quit(99); });
}

static void shutdown() noexcept
{
    test::stage = test::stage == 1 ? 0 : -1;
}

QOTIK_MODULE(Root, "Provider")

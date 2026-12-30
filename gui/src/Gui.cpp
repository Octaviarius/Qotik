#if defined(_WIN32)
#include "windows/Dispatcher.h"
#endif
#include <qotik/core/Application.h>
#include <qotik/gui/Gui.h>

namespace
{
thread_local qotik::Application* current = nullptr;

void startup(qotik::Application& app)
{
#if defined(_WIN32)
    qotik::detail::installDispatcher(app);
#endif
    current = &app;
}

void shutdown() noexcept
{
    current = nullptr;
}
} // namespace

QOTIK_MODULE(Gui)

bool qotik::isGuiThread() noexcept
{
    return current != nullptr;
}

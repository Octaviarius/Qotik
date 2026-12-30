#include <qotik/core/Application.h>
#include <qotik/gui/Gui.h>

namespace
{
thread_local qotik::Application* current = nullptr;

void startup(qotik::Application& app)
{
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

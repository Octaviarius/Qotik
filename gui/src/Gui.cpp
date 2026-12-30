#if defined(_WIN32)
#include "windows/Dispatcher.h"
#include "windows/Surface.h"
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
#if defined(_WIN32)
    qotik::detail::releaseFonts();
    qotik::detail::releaseFactory();
#endif
    current = nullptr;
}
} // namespace

QOTIK_MODULE(Gui)

bool qotik::isGuiThread() noexcept
{
    return current != nullptr;
}

#if defined(_WIN32)
qotik::Application& qotik::detail::application()
{
    if (!current)
    {
        throw std::logic_error("A GUI application is required on this thread");
    }

    return *current;
}
#endif

#if defined(_WIN32)
#include "Outlines.h"
#include "windows/Dispatcher.h"
#include "windows/Surface.h"
#endif
#include <qotik/core/Application.h>
#include <qotik/gui/Gui.h>

namespace
{
#if defined(_WIN32)
thread_local DPI_AWARENESS_CONTEXT previousDpi = nullptr;
#endif
thread_local qotik::Application* current = nullptr;

void startup(qotik::Application& app)
{
#if defined(_WIN32)
    qotik::detail::installDispatcher(app);
    previousDpi = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
#endif
    current = &app;
}

void shutdown() noexcept
{
#if defined(_WIN32)
    qotik::detail::releaseOutlines();
    qotik::detail::releaseFonts();
    qotik::detail::releaseFactory();
    if (previousDpi)
    {
        SetThreadDpiAwarenessContext(previousDpi);
        previousDpi = nullptr;
    }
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

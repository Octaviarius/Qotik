#include "StyleFactories.h"
#include "WidgetLoop.h"

#include <qotik/core/Application.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>
#include <stdexcept>

namespace
{
thread_local std::unique_ptr<qotik::detail::StyleFactories> factories;

thread_local qotik::EventLoop* loop = nullptr;

void startup(qotik::Application& app)
{
    if (!qotik::isGuiThread())
    {
        throw std::logic_error("Widgets requires an active Gui module");
    }

    loop = &app.eventLoop();
    factories.reset(new qotik::detail::StyleFactories(qotik::detail::builtInStyles()));
}

void shutdown() noexcept
{
    qotik::Widget::setDefaultPalette(nullptr);
    qotik::Widget::setDefaultStyle(nullptr);
    factories.reset();
    loop = nullptr;
}
} // namespace

QOTIK_MODULE(Widgets, "Gui")

bool qotik::widgetsAvailable() noexcept
{
    return factories != nullptr;
}

qotik::detail::StyleFactories* qotik::detail::styleFactories() noexcept
{
    return factories.get();
}

qotik::EventLoop& qotik::detail::widgetLoop()
{
    if (!loop)
    {
        throw std::logic_error("Widgets is not running");
    }

    return *loop;
}

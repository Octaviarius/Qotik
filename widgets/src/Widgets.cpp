#include "StyleFactories.h"

#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>
#include <stdexcept>

namespace
{
thread_local std::unique_ptr<qotik::detail::StyleFactories> factories;

void startup(qotik::Application&)
{
    if (!qotik::isGuiThread())
    {
        throw std::logic_error("Widgets requires an active Gui module");
    }

    factories.reset(new qotik::detail::StyleFactories(qotik::detail::builtInStyles()));
}

void shutdown() noexcept
{
    qotik::Widget::setDefaultPalette(nullptr);
    qotik::Widget::setDefaultStyle(nullptr);
    factories.reset();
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

#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>
#include <stdexcept>

namespace
{
thread_local bool active = false;

void startup(qotik::Application&)
{
    if (!qotik::isGuiThread())
    {
        throw std::logic_error("Widgets requires an active Gui module");
    }

    active = true;
}

void shutdown() noexcept
{
    qotik::Widget::setDefaultStyle(nullptr);
    active = false;
}
} // namespace

QOTIK_MODULE(Widgets, "Gui")

bool qotik::widgetsAvailable() noexcept
{
    return active;
}

#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
};

int main()
{
    Application app;
    Host        host;
    int         hits    = 0;
    auto        binding = std::make_shared<Shortcut>('S', true, false, true);
    host.addShortcut(binding);
    binding->activated.connect([&] { ++hits; });
    host.keyPressEvent({'S', false, false, true, false});
    host.keyPressEvent({'S', false, true, true, false});
    host.keyPressEvent({'S', true, true, true, false});
    if (hits != 1)
    {
        return 1;
    }

    binding->autoRepeat = true;
    host.keyPressEvent({'S', true, true, true, false});
    binding->enabled = false;
    host.keyPressEvent({'S', false, true, true, false});
    if (hits != 2)
    {
        return 2;
    }

    binding->enabled = true;
    host.removeShortcut(binding);
    host.keyPressEvent({'S', false, true, true, false});
    host.addShortcut(binding);
    binding.reset();
    host.keyPressEvent({'S', false, true, true, false});
    return hits == 2 ? 0 : 3;
}

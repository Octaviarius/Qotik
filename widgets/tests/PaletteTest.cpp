#include <qotik/core/Application.h>
#include <qotik/widgets/Palette.h>

using namespace qotik;

int main()
{
    Application app;
    Palette     palette;
    auto&       role = palette.accent;
    States      s    = State::Enabled;
    if (role.color(s) != role.normal)
    {
        return 1;
    }

    s |= State::Hovered;
    if (role.color(s) != role.hovered)
    {
        return 2;
    }

    s |= State::Pressed;
    if (role.color(s) != role.pressed)
    {
        return 3;
    }

    s.setFlag(State::Enabled, false);
    return role.color(s) == role.disabled ? 0 : 4;
}

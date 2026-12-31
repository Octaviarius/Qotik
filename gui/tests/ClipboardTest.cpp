#include <qotik/core/Application.h>
#include <qotik/gui/Window.h>

using namespace qotik;
#include <stdexcept>
int main()
{
    Application app;
    Window      window;
    // Only invalid writes are exercised to keep the desktop clipboard intact.
    for (const auto& text : {std::string("a\0b", 3), std::string("\xff")})
    {
        try
        {
            window.setClipboardText(text);
            return 1;
        }
        catch (const std::invalid_argument&)
        {
        }
    }
}

#include <qotik/core/Application.h>
#include <qotik/gui/Window.h>

using namespace qotik;

#include <windows.h>
struct Probe : Window
{
    Point point;
    void  mouseMoveEvent(const MouseEvent& event) override
    {
        point = event.position;
    }
};

int main()
{
    Application app;
    Probe       w;
    w.setTitle("Qotik.Dpi." + std::to_string(GetCurrentProcessId()));
    w.resize(312, 192);
    if (w.devicePixelRatio() <= 0 || w.size() != Size(312, 192))
    {
        return 1;
    }

    auto handle = FindWindowA("Qotik.Window", ("Qotik.Dpi." + std::to_string(GetCurrentProcessId())).c_str());
    if (!handle)
    {
        return 2;
    }

    RECT r;
    GetWindowRect(handle, &r);
    SendMessageW(handle, WM_DPICHANGED, MAKEWPARAM(144, 144), reinterpret_cast<LPARAM>(&r));
    SendMessageW(handle, WM_MOUSEMOVE, 0, MAKELPARAM(30, 60));
    return w.devicePixelRatio() == 1.5f && w.point == Point(20, 40) ? 0 : 3;
}

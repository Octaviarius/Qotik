#include <qotik/core/Application.h>
#include <qotik/gui/Window.h>
#include <windows.h>
using namespace qotik;

class Probe : public Window
{
public:
    unsigned seen = 0;

    void mousePressEvent(const MouseEvent& e) override
    {
        if (e.button == MouseButton::Left && e.position == Point(15, 27))
        {
            seen |= 1;
        }
    }

    void mouseReleaseEvent(const MouseEvent&) override
    {
        seen |= 2;
    }

    void keyPressEvent(const KeyEvent& e) override
    {
        if (e.key == 'A')
        {
            seen |= 4;
        }
    }

    void keyReleaseEvent(const KeyEvent&) override
    {
        seen |= 8;
    }

    void focusEvent(const FocusEvent& e) override
    {
        if (e.focused)
        {
            seen |= 16;
        }
    }

    void resizeEvent(const ResizeEvent& e) override
    {
        if (e.size == Size(320, 220))
        {
            seen |= 32;
        }
    }

    void closeEvent(CloseEvent& e) override
    {
        if (!(seen & 64))
        {
            e.ignore();
            seen |= 64;
        }
    }
};

int main()
{
    Application app;
    Probe       w;
    w.setTitle("QotikProbe" + std::to_string(GetCurrentProcessId()));
    w.resize(320, 220);
    w.show();
    const auto title  = L"QotikProbe" + std::to_wstring(GetCurrentProcessId());
    auto       handle = FindWindowW(L"Qotik.Window", title.c_str());
    if (!handle)
    {
        return 1;
    }

    SendMessageW(handle, WM_LBUTTONDOWN, 0, MAKELPARAM(15, 27));
    SendMessageW(handle, WM_LBUTTONUP, 0, 0);
    SendMessageW(handle, WM_KEYDOWN, 'A', 0);
    SendMessageW(handle, WM_KEYUP, 'A', 0);
    SendMessageW(handle, WM_SETFOCUS, 0, 0);
    SendMessageW(handle, WM_CLOSE, 0, 0);
    if (w.seen != 127 || !w.isVisible())
    {
        return 2;
    }

    PostMessageW(handle, WM_CLOSE, 0, 0);
    return app.exec() == 0 && !w.isVisible() ? 0 : 3;
}

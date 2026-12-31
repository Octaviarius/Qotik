#include <qotik/core/Application.h>
#include <qotik/gui/Window.h>

using namespace qotik;

#include <windows.h>
struct Probe : Window
{
    mutable bool queried = false;
    std::string  text;
    Rect         inputMethodRect() const override
    {
        queried = true;
        return {10, 10, 1, 16};
    }

    void textInputEvent(const std::string& value) override
    {
        text += value;
    }
};

int main()
{
    Application app;
    Probe       w;
    const auto  id = std::to_string(GetCurrentProcessId());
    w.setTitle("QotikIme" + id);
    w.show();
    auto handle = FindWindowW(L"Qotik.Window", (L"QotikIme" + std::to_wstring(GetCurrentProcessId())).c_str());
    if (!handle)
    {
        return 1;
    }

    SendMessageW(handle, WM_IME_STARTCOMPOSITION, 0, 0);
    if (!w.queried || !w.text.empty())
    {
        return 2;
    }

    SendMessageW(handle, WM_IME_CHAR, 0x65e5, 0);
    SendMessageW(handle, WM_IME_ENDCOMPOSITION, 0, 0);
    return w.text != u8"\u65e5";
}

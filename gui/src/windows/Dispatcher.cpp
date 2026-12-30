#include "Dispatcher.h"

#include <qotik/core/Application.h>
#include <stdexcept>
#include <system_error>
#include <windows.h>

namespace
{
class Dispatcher final : public qotik::EventDispatcher
{
public:
    explicit Dispatcher(qotik::Application& app)
        : m_app(app)
    {
        if (!m_event)
        {
            throw std::system_error(GetLastError(), std::system_category(), "CreateEvent");
        }

        // Create the thread message queue before other threads can post.
        MSG message;
        PeekMessageW(&message, nullptr, 0, 0, PM_NOREMOVE);
    }

    ~Dispatcher() override
    {
        CloseHandle(m_event);
    }

    bool processEvents() override
    {
        if (GetCurrentThreadId() != m_thread)
        {
            throw std::logic_error("The GUI loop must run on its creator thread");
        }

        MSG      message;
        unsigned count = 0;

        while (count < 32 && PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            ++count;
            if (message.message == WM_QUIT)
            {
                m_app.quit(static_cast<int>(message.wParam));
                break;
            }

            TranslateMessage(&message);
            DispatchMessageW(&message);

            if (m_app.eventLoop().handle().isStopped())
            {
                break;
            }
        }

        return count != 0;
    }

    void waitUntil(std::chrono::steady_clock::time_point deadline) override
    {
        using namespace std::chrono;
        DWORD timeout = INFINITE;
        if (deadline != steady_clock::time_point::max())
        {
            const auto now = steady_clock::now();
            if (deadline <= now)
            {
                return;
            }

            const auto ms = duration_cast<milliseconds>(deadline - now).count();
            timeout       = ms >= INFINITE - 1 ? INFINITE - 1 : static_cast<DWORD>(ms + 1);
        }

        if (MsgWaitForMultipleObjectsEx(1, &m_event, timeout, QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_FAILED)
        {
            throw std::system_error(GetLastError(), std::system_category(), "Waiting for Windows messages");
        }
    }

    void wakeUp() noexcept override
    {
        SetEvent(m_event);
    }

private:
    qotik::Application& m_app;
    DWORD               m_thread = GetCurrentThreadId();
    HANDLE              m_event  = CreateEventW(nullptr, FALSE, FALSE, nullptr);
};
} // namespace

void qotik::detail::installDispatcher(Application& app)
{
    app.eventLoop().installDispatcher(std::unique_ptr<EventDispatcher>(new Dispatcher(app)));
}

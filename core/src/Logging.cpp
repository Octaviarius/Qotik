#include <cstdio>
#include <qotik/core/Logging.h>

namespace qotik
{
namespace
{
    std::atomic<MessageHandler> currentHandler {nullptr};
} // namespace

MessageHandler installMessageHandler(MessageHandler handler) noexcept
{
    return currentHandler.exchange(handler);
}

Debug::~Debug() noexcept
{
    if (!m_stream)
    {
        return;
    }

    try
    {
        const auto message = m_stream->str();

        if (auto handler = currentHandler.load())
        {
            handler(m_type, m_category, message);
        }
        else
        {
            const char* level = m_type == MessageType::Debug   ? "debug" :
                                m_type == MessageType::Warning ? "warning" :
                                                                 "critical";
            std::fprintf(stderr, "[%s] %s: %s\n", level, m_category.c_str(), message.c_str());
        }
    }
    catch (...)
    {
        // Diagnostics must not interrupt stack unwinding.
    }
}
} // namespace qotik

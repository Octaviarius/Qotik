#include <qotik/core/Logging.h>
#include <stdexcept>

namespace
{
int         calls = 0;
std::string observed;

void receive(qotik::MessageType type, const std::string& category, const std::string& message)
{
    ++calls;

    if (type == qotik::MessageType::Warning)
    {
        observed = category + " " + message;
    }

    if (type == qotik::MessageType::Critical)
    {
        throw std::runtime_error("Handler failure");
    }
}
} // namespace

int main()
{
    using namespace qotik;
    LoggingCategory network("network");
    network.setEnabled(MessageType::Debug, false);
    auto previous = installMessageHandler(receive);

    debug(network) << "Hidden";
    warning(network) << "Retry" << 3;

    {
        auto original = critical();
        auto moved    = std::move(original);
        moved << "Failed";
    }

    auto installed = installMessageHandler(previous);

#ifdef QOTIK_NO_LOGGING
    return !network.isEnabled(MessageType::Warning) && !installed && !calls ? 0 : 1;
#else
    return calls == 2 && observed == "network Retry 3" && installed == receive ? 0 : 2;
#endif
}

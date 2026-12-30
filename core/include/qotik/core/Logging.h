/**
 * \file
 * \brief Stream diagnostics and message filtering.
 */

#ifndef QOTIK_CORE_LOGGING_H
#define QOTIK_CORE_LOGGING_H

#include <atomic>
#include <qotik/core/Export.h>
#include <string>
#include <utility>

#ifndef QOTIK_NO_LOGGING
#include <memory>
#include <sstream>
#endif

namespace qotik
{
/** \addtogroup logging */
/** \{ */

/**
 * \brief Classifies a message for filtering and routing.
 *
 * Levels are independent. Suppressing debug output leaves warnings and
 * critical messages enabled unless explicitly disabled too.
 */
enum class MessageType
{
    /** \brief Routine diagnostic information. */
    Debug,

    /** \brief A recoverable problem that may require attention. */
    Warning,

    /** \brief A serious error. Logging it does not terminate the process. */
    Critical
};

/**
 * \brief A named set of independently enabled message levels.
 *
 * Share a category instance between the sites it controls. Equal names
 * do not couple the filters of separate instances. Concurrent changes
 * affect new messages only.
 */
class LoggingCategory
{
public:
    /**
     * \brief Creates a category with all levels enabled in a logging build.
     * \param name Label copied into each enabled message.
     */
    explicit LoggingCategory(std::string name = "default")
        : m_name(std::move(name))
    {
    }

    /** \brief Returns the label, valid for the lifetime of this category. */
    const std::string& name() const
    {
        return m_name;
    }

    /**
     * \brief Tests the current filter for a message.
     * \param type Level to query.
     * \return False for all levels when logging was removed at build time.
     */
    bool isEnabled(MessageType type) const
    {
#ifdef QOTIK_NO_LOGGING
        (void)type;
        return false;
#else
        return (m_enabled.load() & bit(type)) != 0;
#endif
    }

    /**
     * \brief Changes the filter without affecting other levels.
     * \param type Message level to change.
     * \param enabled True to allow new messages when logging is compiled in.
     */
    void setEnabled(MessageType type, bool enabled)
    {
        if (enabled)
        {
            m_enabled.fetch_or(bit(type));
        }
        else
        {
            m_enabled.fetch_and(~bit(type));
        }
    }

private:
    static unsigned bit(MessageType type)
    {
        const auto index = static_cast<unsigned>(type);

        return index < 3 ? 1u << index : 0u;
    }

    std::string           m_name;
    std::atomic<unsigned> m_enabled {7};
};

/**
 * \brief Receives a level, category name and complete message on the emitting thread.
 *
 * Copy text needed beyond the call. Handlers may run concurrently and
 * must avoid recursively logging through the same handler.
 */
using MessageHandler = void (*)(MessageType, const std::string&, const std::string&);

/**
 * \brief Replaces the process-wide handler for this instance of the library.
 * \param handler Callback to install, or nullptr to restore standard error output.
 * \return The previous handler, or nullptr for the default output or a disabled build.
 *
 * Replacement is atomic. An in-flight callback can finish after this function returns.
 */
#ifndef QOTIK_NO_LOGGING
QOTIK_EXPORT MessageHandler installMessageHandler(MessageHandler handler) noexcept;
#else
inline MessageHandler installMessageHandler(MessageHandler) noexcept
{
    return nullptr;
}
#endif

/**
 * \brief Collects a stream expression and delivers one message at scope exit.
 *
 * Use debug(), warning() or critical() to construct the stream. Each inserted
 * value is separated by a space. Disabled streams skip formatting, but C++
 * still evaluates the operands. Guard expensive work with isEnabled().
 *
 * \code{.cpp}
 * qotik::LoggingCategory network("network");
 * network.setEnabled(qotik::MessageType::Debug, false);
 *
 * qotik::warning(network) << "Retry" << 3;
 * \endcode
 */
class Debug
{
public:
#ifndef QOTIK_NO_LOGGING
    /**
     * \brief Starts a message if the category currently accepts its level.
     * \param type Severity sent to the handler.
     * \param category Filter and label sampled at construction.
     */
    Debug(MessageType type, const LoggingCategory& category)
        : m_type(type)
    {
        if (category.isEnabled(type))
        {
            m_category = category.name();
            m_stream.reset(new std::ostringstream);
        }
    }
#else
    Debug(MessageType, const LoggingCategory&)
    {
    }
#endif

    /**
     * \brief Transfers the pending message so only one destructor delivers it.
     * \param other Stream left inactive by the move.
     */
    Debug(Debug&& other) = default;

#ifndef QOTIK_NO_LOGGING
    /**
     * \brief Delivers the accumulated message, suppressing exceptions from the handler.
     *
     * The default handler writes one line to standard error. A disabled stream
     * or one that has been moved from has no output.
     */
    QOTIK_EXPORT ~Debug() noexcept;
#else
    ~Debug() = default;
#endif

    /**
     * \brief Appends a value using standard stream formatting.
     * \tparam T Type accepted by an output stream.
     * \param value Value formatted during this call.
     * \return This stream for chaining further values.
     */
    template <typename T>
    Debug& operator<<(const T& value)
    {
#ifndef QOTIK_NO_LOGGING
        if (m_stream)
        {
            if (m_space)
            {
                *m_stream << ' ';
            }

            *m_stream << value;
            m_space = true;
        }
#else
        (void)value;
#endif

        return *this;
    }

private:
#ifndef QOTIK_NO_LOGGING
    MessageType                         m_type;
    std::string                         m_category;
    std::unique_ptr<std::ostringstream> m_stream;
    bool                                m_space = false;
#endif
};

/**
 * \brief Starts a debug message using the current category filter.
 * \param category Source of the message, using the default label when omitted.
 * \return A stream that submits one message when the expression ends.
 */
inline Debug debug(const LoggingCategory& category = LoggingCategory())
{
    return Debug(MessageType::Debug, category);
}

/**
 * \brief Starts a warning message using the current category filter.
 * \param category Source of the message, using the default label when omitted.
 * \return A stream that submits one message when the expression ends.
 */
inline Debug warning(const LoggingCategory& category = LoggingCategory())
{
    return Debug(MessageType::Warning, category);
}

/**
 * \brief Starts a critical message using the current category filter.
 * \param category Source of the message, using the default label when omitted.
 * \return A stream that submits one message when the expression ends.
 */
inline Debug critical(const LoggingCategory& category = LoggingCategory())
{
    return Debug(MessageType::Critical, category);
}

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_LOGGING_H

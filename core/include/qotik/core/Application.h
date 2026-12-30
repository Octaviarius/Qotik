/**
 * \file
 * \brief Main event loop and application exit status.
 */

#ifndef QOTIK_CORE_APPLICATION_H
#define QOTIK_CORE_APPLICATION_H

#include <memory>
#include <qotik/core/EventLoop.h>

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Owns the main event loop for one application run.
 *
 * Create the application before timers and receivers that use its loop.
 * Worker threads have their own loops and must be stopped separately.
 *
 * Post startup work before calling exec() and return its result from
 * main(). A quit request made before exec() cancels that work and lets
 * exec() return immediately. Create a new Application for another run.
 *
 * \code{.cpp}
 * qotik::Application app;
 * app.eventLoop().post([&] { app.quit(7); });
 *
 * const int status = app.exec();
 * assert(status == 7);
 * \endcode
 */
class Application
{
public:
    /**
     * \brief Creates the main loop, validates module dependencies and starts each module once.
     *
     * Construct in main() after static registration. Dependencies start before their users.
     * Independent modules have no guaranteed relative order. Module callbacks run on
     * the constructing thread. With modules registered, only one application may be
     * alive at a time. Applications without modules keep independent loops.
     *
     * \throws std::logic_error For duplicate names, missing or cyclic dependencies
     * or overlapping runs with modules. Startup exceptions propagate after the loop
     * stops and previously started modules shut down in reverse order.
     * \see QOTIK_DECLARE_MODULE, QOTIK_MODULE
     */
    QOTIK_EXPORT Application();

    /**
     * \brief Stops the loop and shuts down started modules in reverse order.
     *
     * Destroy on the constructing thread after exec() returns and all callers
     * have stopped using the application. Shutdown cannot enqueue more work.
     */
    QOTIK_EXPORT ~Application() noexcept;

    /** \brief Returns the main loop, which remains valid for the lifetime of this application. */
    EventLoop& eventLoop()
    {
        return m_loop;
    }

    /**
     * \brief Runs the main loop on the calling thread until quit() is requested.
     * \return The exit code supplied to the first quit() or EventLoop::stop() call.
     *
     * \throws std::logic_error If the same loop is already running.
     *
     * An exception escaping a posted callback stops the loop and propagates
     * out of exec(). Catch it at the application boundary or handle it in
     * the callback when later tasks should still run.
     * \see EventLoop::run()
     */
    int exec()
    {
        return m_loop.run();
    }

    /**
     * \brief Requests shutdown of the main loop from any thread.
     * \param exitCode Status returned by exec(). The first request wins.
     *
     * The current callback may finish. Pending tasks and timers are cancelled.
     */
    void quit(int exitCode = 0)
    {
        m_loop.stop(exitCode);
    }

private:
    struct Modules;

    EventLoop                m_loop;
    std::unique_ptr<Modules> m_modules;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_APPLICATION_H

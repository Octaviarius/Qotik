/**
 * \file
 * \brief Main event loop and application exit status.
 */

#ifndef QOTIK_CORE_APPLICATION_H
#define QOTIK_CORE_APPLICATION_H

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
    EventLoop m_loop;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_APPLICATION_H

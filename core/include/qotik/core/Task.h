/**
 * \file
 * \brief C++20 coroutines that resume through Qotik event loops.
 */

#ifndef QOTIK_CORE_TASK_H
#define QOTIK_CORE_TASK_H

#include <qotik/core/Compiler.h>

#if QOTIK_HAS_COROUTINES || defined(QOTIK_DOXYGEN)

#include <condition_variable>
#include <coroutine>
#include <exception>
#include <future>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <qotik/core/Timer.h>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace qotik
{
/** \addtogroup coroutines */
/** \{ */

/**
 * \brief Starts a coroutine immediately and provides a single movable result.
 * \tparam T Value returned by \c co_return, or \c void for a task with no value.
 * Use a movable object type for values. References are unsupported.
 *
 * Available when QOTIK_HAS_COROUTINES is 1. Use \c Task<> as the return type
 * for work without a value. The body runs on the caller until it suspends.
 * Dropping the returned task releases the result observer. Scheduled work
 * continues and any unobserved exception is discarded.
 *
 * \par Selecting a loop
 * Await an EventLoop or EventLoop::Handle to post the continuation to its
 * queue, even when already on that loop. Awaiting a duration in whole
 * milliseconds schedules a single shot on the last selected loop. A delay
 * before selecting a loop throws std::logic_error. Delays outside zero to
 * INT_MAX milliseconds throw std::out_of_range. Zero still yields to the loop.
 *
 * \par Awaiting another task
 * Both \c co_await and result() consume the task, including a named lvalue.
 * An already finished task returns inline. Otherwise the parent resumes on
 * its selected loop. Before selecting a loop, it resumes on the thread
 * completing the child. Exceptions propagate at the point of observation.
 * Start independent tasks before awaiting either to overlap their work.
 *
 * \par Lifetime and cancellation
 * A stopped or expired destination discards a pending continuation and
 * destroys its suspended frame. A cancelled result throws std::future_error
 * with std::future_errc::broken_promise. A parent waiting for a child stays
 * suspended until the child finishes, even if its own loop stops first.
 * Arguments passed by reference, lambda captures and the object of a member
 * coroutine must remain valid across suspension. Prefer parameters by value
 * and use handles for loops that may be destroyed.
 *
 * \include TaskExample.cpp
 */
template <typename T = void>
class Task
{
    template <typename>
    friend class Task;

    using Handle   = EventLoop::Handle;
    using Duration = std::chrono::milliseconds;

    // The last copy of an undelivered callback owns cancellation. Take
    // the frame before resuming so a later suspension has a distinct owner.
    struct Continuation
    {
        std::coroutine_handle<> frame;

        ~Continuation()
        {
            if (frame)
            {
                frame.destroy();
            }
        }

        void resume()
        {
            std::exchange(frame, {}).resume();
        }
    };

    struct Dispatch
    {
        Handle                  target;
        std::optional<Duration> delay;

        bool await_ready() const noexcept
        {
            return false;
        }

        void await_suspend(std::coroutine_handle<> frame) const
        {
            // Another thread may complete and destroy this awaiter during post().
            auto loop     = target;
            auto interval = delay;
            auto next     = std::make_shared<Continuation>();
            auto resume   = [next] { next->resume(); };
            next->frame   = frame;

            try
            {
                if (interval)
                {
                    Timer::singleShot(*interval, loop, resume);
                }
                else
                {
                    loop.post(resume);
                }
            }
            catch (...)
            {
                // Throwing from await_suspend returns ownership to the runtime.
                next->frame = {};
                throw;
            }
        }

        void await_resume() const noexcept
        {
        }
    };

    struct Empty
    {
    };

    using Value = std::conditional_t<std::is_void_v<T>, Empty, T>;

    struct State
    {
        std::mutex              mutex;
        std::condition_variable changed;
        bool                    finished = false;
        std::optional<Value>    value;
        std::exception_ptr      error;
        EventLoop::Task         waiter;

        void finish() noexcept
        {
            EventLoop::Task notify;

            {
                std::lock_guard lock(mutex);
                finished = true;
                notify.swap(waiter);
            }

            changed.notify_all();

            if (notify)
            {
                notify();
            }
        }

        T take()
        {
            if (error)
            {
                std::rethrow_exception(error);
            }

            if (!value)
            {
                throw std::future_error(std::future_errc::broken_promise);
            }

            if constexpr (!std::is_void_v<T>)
            {
                return std::move(*value);
            }
        }
    };

    struct AwaitResult
    {
        std::shared_ptr<State> state;
        std::optional<Handle>  target;

        bool await_ready() const noexcept
        {
            return false;
        }

        bool await_suspend(std::coroutine_handle<> frame) const
        {
            auto            result = state;
            std::lock_guard lock(result->mutex);

            if (result->finished)
            {
                return false;
            }

            auto next      = std::make_shared<Continuation>();
            result->waiter = [next, loop = target] {
                if (!loop)
                {
                    next->resume();
                    return;
                }

                try
                {
                    loop->post([next] { next->resume(); });
                }
                catch (...)
                {
                    // Failure to post cancels the caller just like loop shutdown.
                }
            };

            next->frame = frame;
            return true;
        }

        T await_resume()
        {
            return state->take();
        }
    };

    struct Promise
    {
        std::shared_ptr<State> state = std::make_shared<State>();
        std::optional<Handle>  loop;

        ~Promise()
        {
            state->finish();
        }

        Task get_return_object()
        {
            return Task(state);
        }

        std::suspend_never initial_suspend() const noexcept
        {
            return {};
        }

        std::suspend_never final_suspend() const noexcept
        {
            return {};
        }

        void unhandled_exception() noexcept
        {
            state->error = std::current_exception();
        }

        Dispatch await_transform(EventLoop& target)
        {
            return await_transform(target.handle());
        }

        Dispatch await_transform(Handle target)
        {
            loop = target;
            return {target, {}};
        }

        Dispatch await_transform(Duration delay) const
        {
            if (!loop)
            {
                throw std::logic_error("Select an event loop before awaiting a delay");
            }

            if (delay.count() < 0 || delay.count() > (std::numeric_limits<int>::max)())
            {
                throw std::out_of_range("Invalid coroutine delay");
            }

            return {*loop, delay};
        }

        template <typename U>
        auto await_transform(Task<U>& child) const
        {
            return typename Task<U>::AwaitResult {child.consume(), loop};
        }

        template <typename U>
        auto await_transform(Task<U>&& child) const
        {
            return await_transform(child);
        }
    };

    struct ValuePromise : Promise
    {
        void return_value(Value value)
        {
            this->state->value.emplace(std::move(value));
        }
    };

    struct VoidPromise : Promise
    {
        void return_void() noexcept
        {
            this->state->value.emplace();
        }
    };

public:
    /** \brief Promise type selected by the compiler for value and void coroutines. */
    using promise_type = std::conditional_t<std::is_void_v<T>, VoidPromise, ValuePromise>;

    /**
     * \brief Transfers the right to await or retrieve the result.
     * \param other Task left without a result after the transfer.
     */
    Task(Task&& other) noexcept = default;

    /**
     * \brief Replaces this observer without cancelling its previous work.
     * \param other Task whose result is transferred.
     * \return This task.
     */
    Task& operator=(Task&& other) noexcept = default;

    /**
     * \brief Checks for completion, cancellation or failure without waiting.
     * \return True once the result can be consumed without blocking.
     * \throws std::future_error If this task has been moved from or consumed.
     *
     * Only one caller may manipulate the task object at a time. Its coroutine
     * may run concurrently on a different thread.
     */
    bool isFinished() const
    {
        requireState();
        std::lock_guard lock(m_state->mutex);
        return m_state->finished;
    }

    /**
     * \brief Waits for completion and consumes the result exactly once.
     * \return The value passed to \c co_return, or nothing when T is void.
     * \throws std::future_error With no_state after a move or a previous
     * observation, or broken_promise when a loop discards the continuation.
     *
     * Rethrows any uncaught exception from the coroutine. Use \c co_await
     * inside another task. Blocking a thread needed by this task or its
     * children can deadlock. Calling result() after the loop exits is safe
     * when all dependent tasks have already completed.
     */
    T result()
    {
        auto state = consume();

        {
            std::unique_lock lock(state->mutex);
            state->changed.wait(lock, [&] { return state->finished; });
        }

        return state->take();
    }

private:
    explicit Task(std::shared_ptr<State> state)
        : m_state(std::move(state))
    {
    }

    void requireState() const
    {
        if (!m_state)
        {
            throw std::future_error(std::future_errc::no_state);
        }
    }

    std::shared_ptr<State> consume()
    {
        requireState();
        return std::move(m_state);
    }

    std::shared_ptr<State> m_state;
};

/** \} */
} // namespace qotik

#endif // QOTIK_HAS_COROUTINES

#endif // QOTIK_CORE_TASK_H

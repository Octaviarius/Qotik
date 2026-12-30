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
#include <stop_token>
#include <tuple>
#include <type_traits>
#include <utility>

namespace qotik
{
namespace detail
{
    // One callback owns a suspended frame. Cancellation and delivery race
    // for the address, never for the right to destroy a running coroutine.
    class Continuation : public std::enable_shared_from_this<Continuation>
    {
        struct Cancel
        {
            std::weak_ptr<Continuation> target;

            void operator()() const noexcept
            {
                if (auto owner = target.lock())
                {
                    owner->cancel();
                }
            }
        };

    public:
        explicit Continuation(std::stop_token token)
            : m_token(std::move(token))
        {
        }

        ~Continuation()
        {
            if (auto frame = m_frame.load())
            {
                std::coroutine_handle<>::from_address(frame).destroy();
            }
        }

        void arm(std::coroutine_handle<> frame)
        {
            m_frame.store(frame.address());
        }

        void watch()
        {
            m_watch.emplace(m_token, Cancel {weak_from_this()});
        }

        void resume()
        {
            if (auto address = m_frame.exchange(nullptr))
            {
                auto frame = std::coroutine_handle<>::from_address(address);

                if (m_token.stop_requested())
                {
                    frame.destroy();
                }
                else
                {
                    frame.resume();
                }
            }
        }

        void deliver(const std::optional<EventLoop::Handle>& loop) noexcept
        {
            if (!loop || m_token.stop_requested())
            {
                resume();
                return;
            }

            try
            {
                loop->post([self = shared_from_this()] { self->resume(); });
                watch();
            }
            catch (...)
            {
                cancel();
            }
        }

        void dispatch(EventLoop::Handle                        loop,
                      std::optional<std::chrono::milliseconds> delay,
                      std::coroutine_handle<>                  frame)
        {
            auto resume = [self = shared_from_this()] { self->resume(); };
            arm(frame);

            try
            {
                if (delay)
                {
                    auto task  = std::make_shared<EventLoop::Task>(resume);
                    m_loop     = loop;
                    m_deadline = std::chrono::steady_clock::now() + *delay;
                    m_timer    = task;
                    loop.schedule(m_deadline, task);
                }
                else
                {
                    loop.post(resume);
                }
            }
            catch (...)
            {
                m_frame.store(nullptr);
                throw;
            }

            watch();
        }

    private:
        void cancel()
        {
            if (auto frame = m_frame.exchange(nullptr))
            {
                if (auto task = m_timer.lock())
                {
                    m_loop->cancel(m_deadline, task);
                }

                std::coroutine_handle<>::from_address(frame).destroy();
            }
        }

        std::atomic<void*>                        m_frame {nullptr};
        std::stop_token                           m_token;
        std::optional<std::stop_callback<Cancel>> m_watch;
        std::optional<EventLoop::Handle>          m_loop;
        std::chrono::steady_clock::time_point     m_deadline;
        std::weak_ptr<EventLoop::Task>            m_timer;
    };
} // namespace detail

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
 * \par Awaiting signals
 * Await a Signal lvalue to subscribe once. A signal without arguments
 * returns void. One argument yields an owned value and multiple arguments
 * yield a tuple of decayed values. A selected loop receives the continuation.
 * A disconnected or destroyed signal reports a broken promise. Cancelling
 * the task disconnects its slot. Blocked emissions do not count.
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

    struct Dispatch
    {
        Handle                  target;
        std::optional<Duration> delay;
        std::stop_token         token;

        bool await_ready() const noexcept
        {
            return false;
        }

        void await_suspend(std::coroutine_handle<> frame) const
        {
            auto next = std::make_shared<detail::Continuation>(token);
            next->dispatch(target, delay, frame);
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

        std::stop_source stop;
        bool             cancelled = false;

        bool cancel()
        {
            {
                std::lock_guard lock(mutex);

                if (finished || cancelled)
                {
                    return false;
                }

                cancelled = true;
            }

            stop.request_stop();

            return true;
        }

        void finish() noexcept
        {
            EventLoop::Task notify;

            {
                std::lock_guard lock(mutex);
                cancelled = cancelled || (!value && !error);
                finished  = true;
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
            if (cancelled)
            {
                throw std::future_error(std::future_errc::broken_promise);
            }

            if (error)
            {
                std::rethrow_exception(error);
            }

            if constexpr (!std::is_void_v<T>)
            {
                return std::move(*value);
            }
        }
    };

    struct Subscription
    {
        struct Disconnect
        {
            Connection connection;

            void operator()() const noexcept
            {
                connection.disconnect();
            }
        };

        std::shared_ptr<State>                        state = std::make_shared<State>();
        std::optional<std::stop_callback<Disconnect>> stop;

        ~Subscription()
        {
            if (state)
            {
                state->finish();
            }
        }

        template <typename... Args>
        void receive(Args&&... args)
        {
            // connectOnce selects one emitter before invoking the slot.
            auto result = std::move(state);

            try
            {
                result->value.emplace(std::forward<Args>(args)...);
            }
            catch (...)
            {
                result->error = std::current_exception();
            }

            result->finish();
        }
    };

    template <typename... Args>
    static Task subscribe(Signal<Args...>& signal)
    {
        auto slot       = std::make_shared<Subscription>();
        auto state      = slot->state;
        auto connection = signal.connectOnce([slot](Args... args) { slot->receive(std::forward<Args>(args)...); });
        slot->stop.emplace(state->stop.get_token(), typename Subscription::Disconnect {connection});

        return Task(std::move(state));
    }

    struct AwaitResult
    {
        std::shared_ptr<State> state;
        std::optional<Handle>  target;
        std::stop_token        token;

        struct CancelChild
        {
            std::weak_ptr<State> state;

            void operator()() const noexcept
            {
                if (auto child = state.lock())
                {
                    child->cancel();
                }
            }
        };

        std::optional<std::stop_callback<CancelChild>> cancellation;

        bool await_ready() const noexcept
        {
            return false;
        }

        bool await_suspend(std::coroutine_handle<> frame)
        {
            auto result = state;
            cancellation.emplace(token, CancelChild {result});
            std::lock_guard lock(result->mutex);

            if (result->finished)
            {
                return false;
            }

            auto next      = std::make_shared<detail::Continuation>(token);
            result->waiter = [next, loop = target] { next->deliver(loop); };
            next->arm(frame);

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

        template <typename... Args>
        auto await_transform(Signal<Args...>& signal) const
        {
            using Values = std::tuple<std::decay_t<Args>...>;

            if constexpr (sizeof...(Args) == 0)
            {
                return await_transform(Task<void>::subscribe(signal));
            }
            else if constexpr (sizeof...(Args) == 1)
            {
                return await_transform(Task<std::tuple_element_t<0, Values>>::subscribe(signal));
            }
            else
            {
                return await_transform(Task<Values>::subscribe(signal));
            }
        }

        Dispatch await_transform(EventLoop& target)
        {
            return await_transform(target.handle());
        }

        Dispatch await_transform(Handle target)
        {
            loop = target;
            return {target, {}, state->stop.get_token()};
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

            return {*loop, delay, state->stop.get_token()};
        }

        template <typename U>
        auto await_transform(Task<U>& child) const
        {
            return typename Task<U>::AwaitResult {child.consume(), loop, state->stop.get_token(), {}};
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
     * \brief Requests cooperative cancellation of pending work and the child being awaited.
     * \return True for the first request before completion. Later requests return false.
     * \throws std::future_error If this task no longer has a result observer.
     *
     * A suspended frame can be destroyed on the requesting thread. Running code
     * is never interrupted. The next suspension or return observes the request.
     * result() and an awaiting parent receive std::future_errc::broken_promise.
     */
    bool cancel()
    {
        requireState();
        auto state = m_state;
        return state->cancel();
    }

    /**
     * \brief Reports explicit cancellation or disposal of a suspended continuation.
     * \return True once cancellation is requested, even while a running step finishes.
     * \throws std::future_error If the task has been consumed or moved from.
     */
    bool isCancelled() const
    {
        requireState();
        std::lock_guard lock(m_state->mutex);
        return m_state->cancelled;
    }

    /**
     * \brief Returns a token for observing explicit cancellation from another thread.
     * \return A copyable token that remains valid after moving the task.
     * \throws std::future_error If the task has been consumed or moved from.
     *
     * Register callbacks before starting work that needs the notification.
     * Callbacks run synchronously during cancel() and must not throw.
     */
    std::stop_token stopToken() const
    {
        requireState();
        return m_state->stop.get_token();
    }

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

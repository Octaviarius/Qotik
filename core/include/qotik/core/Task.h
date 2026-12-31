/**
 * \file
 * \brief C++20 coroutines that resume through Qotik event loops.
 */

#pragma once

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
#include <system_error>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace qotik
{
#if defined(QOTIK_COMPILER_GCC) && QOTIK_COMPILER_VERSION >= 150200
#define QOTIK_DEFER_FRAME_RELEASE
#endif

namespace detail
{
    template <bool All, typename... T>
    class Group;

    template <typename T>
    struct Deadline;

    struct Delay
    {
        EventLoop::Handle         loop;
        std::chrono::milliseconds delay;
    };

#ifdef QOTIK_DEFER_FRAME_RELEASE
    // GCC PR c++/127320. The coroutine entry function and a worker finishing
    // the frame can both decrement GCC's non-atomic frame count. A caller can
    // only use or drop its Task once the entry function has returned.
    class FrameLifetime
    {
    public:
        bool deferCompletion(std::coroutine_handle<> frame) noexcept
        {
            // Only normal completion on the creating thread can let GCC
            // handle startup cleanup. Explicit destroy() bypasses that path.
            return m_creator != std::this_thread::get_id() && defer(frame);
        }

        bool defer(std::coroutine_handle<> frame) noexcept
        {
            // Publishing the frame may let the observer destroy it immediately.
            void* empty = nullptr;
            return m_pending.compare_exchange_strong(empty, frame.address());
        }

        void observe() noexcept
        {
            // Our own address marks an observer that arrived first.
            auto frame = m_pending.exchange(this);

            if (frame && frame != this)
            {
                std::coroutine_handle<>::from_address(frame).destroy();
            }
        }

    private:
        const std::thread::id m_creator = std::this_thread::get_id();
        std::atomic<void*>    m_pending {nullptr};
    };

    struct FinalSuspend : std::suspend_always
    {
        template <typename Promise>
        bool await_suspend(std::coroutine_handle<Promise> frame) const noexcept
        {
            return frame.promise().state->lifetime.deferCompletion(frame);
        }
    };
#endif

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
                destroy(frame);
            }
        }

        template <typename Promise>
        void arm(std::coroutine_handle<Promise> frame)
        {
#ifdef QOTIK_DEFER_FRAME_RELEASE
            m_lifetime = &frame.promise().state->lifetime;
#endif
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
                if (m_token.stop_requested())
                {
                    destroy(address);
                }
                else
                {
                    std::coroutine_handle<>::from_address(address).resume();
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
                loop->enqueue(callback());
                watch();
            }
            catch (...)
            {
                cancel();
            }
        }

        void dispatch(EventLoop::Handle loop, std::optional<std::chrono::milliseconds> delay)
        {
            try
            {
                if (delay)
                {
                    auto task  = callback();
                    m_loop     = loop;
                    m_deadline = std::chrono::steady_clock::now() + *delay;
                    loop.schedule(m_deadline, task);
                }
                else
                {
                    loop.enqueue(callback());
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
        void destroy(void* address) noexcept
        {
            auto frame = std::coroutine_handle<>::from_address(address);

#ifdef QOTIK_DEFER_FRAME_RELEASE
            if (m_lifetime->defer(frame))
            {
                return;
            }
#endif

            frame.destroy();
        }

        // Alias the callback into the continuation's existing control block.
        // The queue keeps the owner alive until dispatch or cancellation.
        std::shared_ptr<EventLoop::Task> callback()
        {
            return {shared_from_this(), &m_callback};
        }

        void cancel()
        {
            if (auto frame = m_frame.exchange(nullptr))
            {
                if (m_loop)
                {
                    m_loop->cancel(m_deadline, callback());
                }

                destroy(frame);
            }
        }

#ifdef QOTIK_DEFER_FRAME_RELEASE
        FrameLifetime* m_lifetime = nullptr;
#endif
        std::atomic<void*>                        m_frame {nullptr};
        std::stop_token                           m_token;
        std::optional<std::stop_callback<Cancel>> m_watch;
        std::optional<EventLoop::Handle>          m_loop;
        std::chrono::steady_clock::time_point     m_deadline;
        EventLoop::Task                           m_callback = [this] { resume(); };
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
 * With GCC 15.2 and later, completion on another thread or a discarded
 * continuation can retain the frame and by-value arguments until the
 * returned task is first observed, moved or destroyed. This also applies
 * when the destination has already stopped on the calling thread.
 * Observe the task before waiting for a parameter's destructor to run.
 * This avoids a compiler race during startup.
 *
 * \include TaskExample.cpp
 */
template <typename T = void>
class Task
{
    template <typename>
    friend class Task;

    template <bool, typename...>
    friend class detail::Group;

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

        template <typename Promise>
        void await_suspend(std::coroutine_handle<Promise> frame) const
        {
            auto next = std::make_shared<detail::Continuation>(token);
            next->arm(frame);
            next->dispatch(target, delay);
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
#ifdef QOTIK_DEFER_FRAME_RELEASE
        detail::FrameLifetime lifetime;
#endif
        std::mutex mutex;
#if !defined(__cpp_lib_atomic_wait)
        std::condition_variable changed;
#endif
        std::atomic<bool>    finished {false};
        std::optional<Value> value;
        std::exception_ptr   error;
        EventLoop::Task      waiter;

        std::stop_source stop;
        bool             cancelled = false;

        explicit State(std::stop_source source = {})
            : stop(std::move(source))
        {
        }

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
                finished.store(true, std::memory_order_release);
                notify.swap(waiter);
            }

#if defined(__cpp_lib_atomic_wait)
            finished.notify_all();
#else
            changed.notify_all();
#endif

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

        template <typename Parent>
        bool await_suspend(std::coroutine_handle<Parent> frame)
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
        std::shared_ptr<State> state = std::make_shared<State>(std::stop_source(std::nostopstate));
        std::optional<Handle>  loop;

        std::stop_token token()
        {
            // The first suspension precedes publication of the result observer.
            if (!state->stop.stop_possible())
            {
                state->stop = std::stop_source();
            }

            return state->stop.get_token();
        }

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

        auto final_suspend() const noexcept
        {
#ifdef QOTIK_DEFER_FRAME_RELEASE
            return detail::FinalSuspend {};
#else
            return std::suspend_never {};
#endif
        }

        void unhandled_exception() noexcept
        {
            state->error = std::current_exception();
        }

        template <typename... Args>
        auto await_transform(Signal<Args...>& signal)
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

        template <typename U>
        auto await_transform(detail::Deadline<U> operation)
        {
            if (!loop)
            {
                operation.task.cancel();
                throw std::logic_error("Select a loop before awaiting a timeout");
            }

            if (operation.delay.count() < 0 || operation.delay.count() > (std::numeric_limits<int>::max)())
            {
                operation.task.cancel();
                throw std::out_of_range("Invalid task timeout");
            }

            return await_transform(operation.start(*loop));
        }

        Dispatch await_transform(detail::Delay timer)
        {
            loop = timer.loop;
            return await_transform(timer.delay);
        }

        Dispatch await_transform(EventLoop& target)
        {
            return await_transform(target.handle());
        }

        Dispatch await_transform(Handle target)
        {
            loop = target;
            return {target, {}, token()};
        }

        Dispatch await_transform(Duration delay)
        {
            if (!loop)
            {
                throw std::logic_error("Select an event loop before awaiting a delay");
            }

            if (delay.count() < 0 || delay.count() > (std::numeric_limits<int>::max)())
            {
                throw std::out_of_range("Invalid coroutine delay");
            }

            return {*loop, delay, token()};
        }

        template <typename U>
        auto await_transform(Task<U>& child)
        {
            return typename Task<U>::AwaitResult {child.consume(), loop, token(), {}};
        }

        template <typename U>
        auto await_transform(Task<U>&& child)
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
    Task(Task&& other) noexcept
        : m_state(std::move(other.m_state))
    {
        releaseFrame();
    }

    /**
     * \brief Replaces this observer without cancelling its previous work.
     * \param other Task whose result is transferred.
     * \return This task.
     */
    Task& operator=(Task&& other) noexcept
    {
        releaseFrame();
        m_state = std::move(other.m_state);
        releaseFrame();

        return *this;
    }

    /** \brief Releases the observer without cancelling outstanding work. */
    ~Task()
    {
        releaseFrame();
    }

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
        return m_state->finished.load(std::memory_order_acquire);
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

#if defined(__cpp_lib_atomic_wait)
        state->finished.wait(false, std::memory_order_acquire);
#else
        {
            std::unique_lock lock(state->mutex);
            state->changed.wait(lock, [&] { return state->finished.load(); });
        }
#endif

        return state->take();
    }

private:
    explicit Task(std::shared_ptr<State> state)
        : m_state(std::move(state))
    {
    }

    void releaseFrame() const noexcept
    {
#ifdef QOTIK_DEFER_FRAME_RELEASE
        if (m_state)
        {
            m_state->lifetime.observe();
        }
#endif
    }

    void requireState() const
    {
        if (!m_state)
        {
            throw std::future_error(std::future_errc::no_state);
        }

        releaseFrame();
    }

    std::shared_ptr<State> consume()
    {
        requireState();
        return std::move(m_state);
    }

    std::shared_ptr<State> m_state;
};

/** \} */

namespace detail
{
    template <bool All, typename... T>
    class Group : public std::enable_shared_from_this<Group<All, T...>>
    {
        template <typename U>
        using Output = std::conditional_t<std::is_void_v<U>, std::monostate, U>;

        using Result  = std::conditional_t<All, std::tuple<Output<T>...>, std::variant<Output<T>...>>;
        using Indices = std::index_sequence_for<T...>;

        struct Stop
        {
            std::weak_ptr<Group> owner;

            void operator()() const noexcept
            {
                if (auto group = owner.lock())
                {
                    group->cancel();
                }
            }
        };

    public:
        static Task<Result> start(Task<T>... tasks)
        {
            auto group      = std::make_shared<Group>();
            group->m_inputs = std::make_tuple(tasks.consume()...);
            group->m_stop.emplace(group->m_result->stop.get_token(), Stop {group});

            try
            {
                group->subscribe(Indices {});
            }
            catch (...)
            {
                group->cancel();
                throw;
            }

            return Task<Result>(group->m_result);
        }

    private:
        template <std::size_t... I>
        void subscribe(std::index_sequence<I...>)
        {
            (observe<I>(), ...);
        }

        template <std::size_t I>
        void observe()
        {
            auto& input = std::get<I>(m_inputs);

            {
                std::lock_guard lock(input->mutex);

                if (m_done.load())
                {
                    return;
                }

                if (!input->finished)
                {
                    input->waiter = [self = this->shared_from_this()] { self->template complete<I>(); };
                    return;
                }
            }

            complete<I>();
        }

        void cancelInputs()
        {
            std::apply([](auto&... input) { (input->cancel(), ...); }, m_inputs);
        }

        void cancel()
        {
            if (!m_done.exchange(true))
            {
                cancelInputs();
                m_result->finish();
            }
        }

        template <std::size_t I>
        auto take()
        {
            auto& input = std::get<I>(m_inputs);

            if constexpr (std::is_void_v<decltype(input->take())>)
            {
                input->take();
                return std::monostate {};
            }
            else
            {
                return input->take();
            }
        }

        template <std::size_t... I>
        void collect(std::index_sequence<I...>)
        {
            m_result->value.emplace(take<I>()...);
        }

        template <std::size_t I>
        void complete() noexcept
        {
            if constexpr (All)
            {
                if (m_remaining.fetch_sub(1) != 1)
                {
                    return;
                }
            }

            if (m_done.exchange(true))
            {
                return;
            }

            try
            {
                if constexpr (All)
                {
                    collect(Indices {});
                }
                else
                {
                    cancelInputs();
                    m_result->value.emplace(std::in_place_index<I>, take<I>());
                }
            }
            catch (...)
            {
                m_result->error = std::current_exception();
            }

            m_result->finish();
        }

        std::tuple<std::shared_ptr<typename Task<T>::State>...> m_inputs;
        std::shared_ptr<typename Task<Result>::State> m_result = std::make_shared<typename Task<Result>::State>();
        std::optional<std::stop_callback<Stop>>       m_stop;
        std::atomic<std::size_t>                      m_remaining {sizeof...(T)};
        std::atomic<bool>                             m_done {false};
    };

    template <typename T>
    struct Deadline
    {
        Task<T>                   task;
        std::chrono::milliseconds delay;

        static Task<> alarm(Delay timeout)
        {
            co_await timeout;
        }

        Task<T> start(EventLoop::Handle loop)
        {
            return race(std::move(task), alarm({loop, delay}));
        }

        static Task<T> race(Task<T> work, Task<> timer)
        {
            auto result = co_await Group<false, T, void>::start(std::move(work), std::move(timer));

            if (result.index() == 1)
            {
                throw std::system_error(std::make_error_code(std::errc::timed_out));
            }

            if constexpr (!std::is_void_v<T>)
            {
                co_return std::get<0>(std::move(result));
            }
        }
    };
} // namespace detail

/** \addtogroup coroutines */
/** \{ */

/**
 * \brief Waits for every task and collects values in argument order.
 * \tparam T Result types of one or more already started tasks.
 * \param tasks Tasks to consume. Move named tasks into the call.
 * \return A task yielding a tuple with std::monostate for each void result.
 *
 * The tasks run independently. An input failure propagates once all inputs
 * have finished. Cancelling the group requests cancellation of each input.
 * \code{.cpp}
 * auto [latency, bytes] = co_await qotik::whenAll(ping(), download());
 * \endcode
 */
template <typename... T>
    requires(sizeof...(T) > 0)
auto whenAll(Task<T>... tasks)
{
    return detail::Group<true, T...>::start(std::move(tasks)...);
}

/**
 * \brief Returns the first completion and requests cancellation of the other tasks.
 * \tparam T Result types of the competing tasks.
 * \param tasks One or more tasks to consume.
 * \return A task yielding a variant. Its index identifies the winning argument,
 * even for repeated types. A void result becomes std::monostate.
 *
 * Ready inputs are checked from left to right. A winning exception is
 * rethrown at observation. Cancellation cannot interrupt running code,
 * so keep shared inputs alive until all users have released them.
 */
template <typename... T>
    requires(sizeof...(T) > 0)
auto whenAny(Task<T>... tasks)
{
    return detail::Group<false, T...>::start(std::move(tasks)...);
}

/**
 * \brief Limits the time spent awaiting a task on the current event loop.
 * \tparam T Result of the operation, including void.
 * \param task Operation to consume. It can already be running.
 * \param delay Relative timeout from zero through INT_MAX milliseconds.
 * \return An expression for use with \c co_await in a Qotik task.
 *
 * Await a loop first. Otherwise awaiting the expression throws std::logic_error.
 * An invalid delay raises std::out_of_range. If the timer wins, cancellation
 * is requested and the caller receives std::system_error with std::errc::timed_out.
 * A busy loop may dispatch the timeout late. Success removes the timer.
 */
template <typename T>
auto timeout(Task<T> task, std::chrono::milliseconds delay)
{
    return detail::Deadline<T> {std::move(task), delay};
}

/** \} */
} // namespace qotik

#undef QOTIK_DEFER_FRAME_RELEASE
#endif // QOTIK_HAS_COROUTINES

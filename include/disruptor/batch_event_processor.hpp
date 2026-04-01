#pragma once

#include "disruptor/core/exceptions.hpp"
#include "disruptor/core/processor_traits.hpp"
#include "disruptor/event_handler.hpp"
#include "disruptor/event_processor.hpp"
#include "disruptor/exception_handler.hpp"

#include <atomic>
#include <cstddef>
#include <exception>
#include <stop_token>
#include <utility>

namespace disruptor {

template <
    typename DataProvider,
    typename Barrier,
    typename Handler,
    typename ExceptionHandler = default_exception_handler<typename DataProvider::event_type>,
    typename Traits = core::default_processor_traits<>>
class batch_event_processor
{
public:
    using data_provider_type = DataProvider;
    using barrier_type = Barrier;
    using handler_type = Handler;
    using exception_handler_type = ExceptionHandler;
    using traits_type = Traits;
    using sequence_type = typename traits_type::sequence_type;
    using value_type = typename sequence_type::value_type;
    using event_type = typename data_provider_type::event_type;

    /// Creates a processor that drains events from a barrier and dispatches them to a handler.
    batch_event_processor(
        data_provider_type& data_provider,
        barrier_type& sequence_barrier,
        handler_type handler,
        exception_handler_type exception_handler = {})
        : data_provider_(&data_provider),
          sequence_barrier_(&sequence_barrier),
          handler_(std::move(handler)),
          exception_handler_(std::move(exception_handler))
    {
        static_assert(
            disruptor::event_handler<handler_type, event_type, value_type>,
            "handler must satisfy the disruptor event_handler contract");
    }

    /// Returns the sequence that tracks this processor's progress through the ring.
    [[nodiscard]] auto sequence() noexcept -> sequence_type&
    {
        return sequence_;
    }

    /// Returns the sequence that tracks this processor's progress through the ring.
    [[nodiscard]] auto sequence() const noexcept -> const sequence_type&
    {
        return sequence_;
    }

    /// Returns the barrier this processor waits on.
    [[nodiscard]] auto sequence_barrier() noexcept -> barrier_type&
    {
        return *sequence_barrier_;
    }

    /// Returns the barrier this processor waits on.
    [[nodiscard]] auto sequence_barrier() const noexcept -> const barrier_type&
    {
        return *sequence_barrier_;
    }

    /// Returns the handler that receives dispatched events.
    [[nodiscard]] auto handler() noexcept -> handler_type&
    {
        return handler_;
    }

    /// Returns the handler that receives dispatched events.
    [[nodiscard]] auto handler() const noexcept -> const handler_type&
    {
        return handler_;
    }

    /// Replaces the exception handler used for lifecycle and event-processing failures.
    void set_exception_handler(exception_handler_type exception_handler)
    {
        exception_handler_ = std::move(exception_handler);
    }

    /// Requests that the processing loop stop at the next clean break.
    void halt() noexcept
    {
        halted_.store(true, std::memory_order_release);
        state_.store(event_processor_state::halted, std::memory_order_release);
        sequence_barrier_->alert();
    }

    /// Reports whether the processor is currently in the running state.
    [[nodiscard]] auto is_running() const noexcept -> bool
    {
        return state_.load(std::memory_order_acquire) == event_processor_state::running;
    }

    /// Runs the event loop until halted or the supplied stop token is requested.
    void run(std::stop_token stop_token = {})
    {
        state_.store(event_processor_state::running, std::memory_order_release);
        halted_.store(false, std::memory_order_release);

        try {
            notify_on_start(handler_);
        } catch (...) {
            exception_handler_.handle_on_start_exception(std::current_exception());
        }

        auto next_sequence = sequence_.value(std::memory_order_relaxed) + 1;

        while (!stop_token.stop_requested() && !halted_.load(std::memory_order_acquire)) {
            try {
                const auto available_sequence = sequence_barrier_->wait_for(next_sequence);
                if (available_sequence < next_sequence) {
                    continue;
                }

                const auto batch_size =
                    static_cast<std::size_t>(available_sequence - next_sequence + 1);
                notify_on_batch_start(handler_, batch_size, batch_size);

                while (next_sequence <= available_sequence) {
                    auto& event = data_provider_->get(next_sequence);
                    invoke_event_handler(handler_, event, next_sequence, next_sequence == available_sequence);
                    ++next_sequence;
                }

                sequence_.set(available_sequence);
            } catch (const core::timeout_exception&) {
                try {
                    notify_on_timeout(handler_, sequence_.value());
                } catch (...) {
                    exception_handler_.handle_on_timeout_exception(
                        std::current_exception(),
                        sequence_.value());
                }
            } catch (const core::alert_exception&) {
                if (halted_.load(std::memory_order_acquire) || stop_token.stop_requested()) {
                    break;
                }
            } catch (...) {
                exception_handler_.handle_event_exception(
                    std::current_exception(),
                    next_sequence,
                    nullptr);
                sequence_.set(next_sequence);
                ++next_sequence;
            }
        }

        try {
            notify_on_shutdown(handler_);
        } catch (...) {
            exception_handler_.handle_on_shutdown_exception(std::current_exception());
        }

        state_.store(event_processor_state::idle, std::memory_order_release);
        halted_.store(false, std::memory_order_release);
    }

private:
    data_provider_type* data_provider_ = nullptr;
    barrier_type* sequence_barrier_ = nullptr;
    handler_type handler_;
    exception_handler_type exception_handler_;
    sequence_type sequence_ {};
    std::atomic<event_processor_state> state_ { event_processor_state::idle };
    std::atomic_bool halted_ { false };
};

} // namespace disruptor

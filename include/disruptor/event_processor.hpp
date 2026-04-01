#pragma once

#include <concepts>
#include <stop_token>

namespace disruptor {

enum class event_processor_state
{
    /// The processor has been constructed but is not actively consuming events.
    idle,
    /// The processor is currently waiting for or dispatching events.
    running,
    /// The processor has been asked to stop and should no longer consume events.
    halted
};

/// Matches processor types that expose the minimal run, halt, and status surface used by the runtime facade.
template <typename Processor>
concept event_processor =
    requires(Processor& processor, std::stop_token stop_token)
    {
        { processor.run(stop_token) } -> std::same_as<void>;
        { processor.halt() } -> std::same_as<void>;
        { processor.is_running() } -> std::convertible_to<bool>;
    };

} // namespace disruptor

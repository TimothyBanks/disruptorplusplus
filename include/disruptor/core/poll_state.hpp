#pragma once

namespace disruptor::core {

/// Describes the result of a non-blocking poll attempt.
enum class poll_state
{
    /// One or more events were dispatched to the poll handler.
    processing,
    /// The poller is waiting for another sequence to become visible through its gating sequences.
    gating,
    /// No event was available and no gating dependency was blocking progress.
    idle
};

} // namespace disruptor::core

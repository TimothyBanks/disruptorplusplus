#pragma once

namespace disruptor::core {

/// Selects whether publication is coordinated for one producer thread or many.
enum class producer_mode
{
    /// Optimizes sequencing for exactly one publishing thread.
    single,
    /// Uses synchronization suitable for multiple concurrent publishing threads.
    multi
};

} // namespace disruptor::core

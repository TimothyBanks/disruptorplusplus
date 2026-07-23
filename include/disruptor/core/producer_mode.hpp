#pragma once

#include <cstdint>

namespace disruptor::core {

/// Selects whether publication is coordinated for one producer thread or many.
enum class producer_mode : uint8_t
{
  /// Optimizes sequencing for exactly one publishing thread.
  single = 0,
  /// Uses synchronization suitable for multiple concurrent publishing threads.
  multi = 1
};

} // namespace disruptor::core

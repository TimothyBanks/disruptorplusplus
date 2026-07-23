#pragma once

namespace disruptor::core {

/// Describes the result of a non-blocking poll attempt.
enum class poll_state : uint8_t
{
  /// One or more events were dispatched to the poll handler.
  processing = 0,
  /// The poller is waiting for another sequence to become visible through its
  /// gating sequences.
  gating = 1,
  /// No event was available and no gating dependency was blocking progress.
  idle = 2
};

} // namespace disruptor::core

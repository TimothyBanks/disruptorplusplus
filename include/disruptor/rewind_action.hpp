#pragma once

#include <cstdint>

namespace disruptor {

/// Describes how a batch processor should react after a rewindable failure.
enum class rewind_action : std::uint8_t
{
  /// Reset the batch and attempt to process it again.
  rewind = 0,
  /// Propagate the failure instead of retrying.
  rethrow_exception = 1
};

} // namespace disruptor

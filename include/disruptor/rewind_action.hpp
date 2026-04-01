#pragma once

namespace disruptor {

/// Describes how a batch processor should react after a rewindable failure.
enum class rewind_action
{
    /// Reset the batch and attempt to process it again.
    rewind,
    /// Propagate the failure instead of retrying.
    rethrow_exception
};

} // namespace disruptor

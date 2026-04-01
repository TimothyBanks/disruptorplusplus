#pragma once

#include "disruptor/core/producer_policy.hpp"
#include "disruptor/core/sequencer.hpp"

namespace disruptor::core {

/// Convenience alias for a sequencer specialized for exactly one publisher
/// thread.
template <typename WaitStrategy = wait_strategies::blocking_wait_strategy,
          typename Traits = default_sequencer_traits<>>
using single_producer_sequencer =
    sequencer<single_producer_policy, WaitStrategy, Traits>;

}  // namespace disruptor::core

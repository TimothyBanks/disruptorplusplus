#pragma once

#include "disruptor/core/producer_policy.hpp"
#include "disruptor/core/sequencer.hpp"

namespace disruptor::core {

/// Convenience alias for a sequencer specialized for concurrent publisher
/// threads.
template <typename WaitStrategy = wait_strategies::blocking_wait_strategy,
          typename Traits = default_sequencer_traits<>>
using multi_producer_sequencer =
    sequencer<multi_producer_policy, WaitStrategy, Traits>;

}  // namespace disruptor::core

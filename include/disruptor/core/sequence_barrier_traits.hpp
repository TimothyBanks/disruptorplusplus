#pragma once

#include "disruptor/core/sequence.hpp"

namespace disruptor::core {

template <typename Sequence = sequence<>>
struct default_sequence_barrier_traits
{
    /// Sequence type used for the tracked cursor and dependency sequences.
    using sequence_type = Sequence;
};

} // namespace disruptor::core

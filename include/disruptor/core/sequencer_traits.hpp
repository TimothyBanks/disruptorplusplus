#pragma once

#include "disruptor/core/sequence.hpp"

#include <cstddef>
#include <limits>

namespace disruptor::core {

template <typename Sequence = sequence<>>
struct default_sequencer_traits
{
    /// Sequence type used for the cursor and gating sequences.
    using sequence_type = Sequence;
    /// Size type used for capacities and claim sizes.
    using size_type = std::size_t;

    /// Maximum batch size accepted by sequencer claim APIs.
    static constexpr size_type max_batch_size = std::numeric_limits<size_type>::max();
};

} // namespace disruptor::core

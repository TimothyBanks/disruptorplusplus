#pragma once

#include "disruptor/core/sequence.hpp"

#include <cstddef>
#include <limits>

namespace disruptor::core {

template <typename Sequence = sequence<>>
struct default_processor_traits {
  /// Sequence type used to track the processor's progress through the ring.
  using sequence_type = Sequence;

  /// Maximum number of events a processor should handle in one batch by
  /// default.
  static constexpr std::size_t max_batch_size =
      std::numeric_limits<std::size_t>::max();
};

}  // namespace disruptor::core

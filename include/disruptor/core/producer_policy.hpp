#pragma once

#include "disruptor/core/multi_producer_policy.hpp"
#include "disruptor/core/single_producer_policy.hpp"

namespace disruptor::core {
/// Maps a producer policy tag to its corresponding producer mode.
template <typename ProducerPolicy>
inline constexpr producer_mode producer_mode_for = ProducerPolicy::mode;
}  // namespace disruptor::core

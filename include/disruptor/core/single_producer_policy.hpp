#pragma once

#include "disruptor/core/producer_mode.hpp"

namespace disruptor::core {

/// Policy tag selecting the single-producer sequencing path.
struct single_producer_policy
{
    /// Advertises the producer mode associated with this policy.
    static constexpr producer_mode mode = producer_mode::single;
};

} // namespace disruptor::core

#pragma once

#include <atomic>
#include <cstdint>

namespace disruptor::core {

/// Defines the atomic storage and ordering model used by sequence counters.
struct default_sequence_traits
{
    /// Integral type used to represent published positions.
    using value_type = std::int64_t;

    /// Initial value used before any slot has been published.
    static constexpr value_type initial_value = -1;
    /// Default memory order for sequence loads.
    static constexpr std::memory_order load_order = std::memory_order_acquire;
    /// Default memory order for sequence stores.
    static constexpr std::memory_order store_order = std::memory_order_release;
    /// Default memory order for read-modify-write sequence operations.
    static constexpr std::memory_order read_modify_write_order = std::memory_order_acq_rel;
};

} // namespace disruptor::core

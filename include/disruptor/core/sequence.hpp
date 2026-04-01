#pragma once

#include "disruptor/core/cacheline.hpp"
#include "disruptor/core/sequence_traits.hpp"

#include <atomic>

namespace disruptor::core {

template <typename Traits = default_sequence_traits>
class sequence
{
public:
    using traits_type = Traits;
    using value_type = typename traits_type::value_type;

    static constexpr value_type initial_value = traits_type::initial_value;

    /// Creates a sequence initialized to the traits-defined starting value.
    sequence() noexcept
        : sequence(initial_value)
    {
    }

    /// Creates a sequence with an explicit starting value.
    explicit sequence(value_type initial) noexcept
        : value_(initial)
    {
    }

    /// Returns the current sequence value using the requested memory ordering.
    [[nodiscard]] auto value(
        std::memory_order order = traits_type::load_order) const noexcept -> value_type
    {
        return value_.load(order);
    }

    /// Stores a new sequence value using the requested memory ordering.
    void set(value_type next, std::memory_order order = traits_type::store_order) noexcept
    {
        value_.store(next, order);
    }

    /// Increments the sequence by one and returns the updated value.
    [[nodiscard]] auto increment_and_get(
        std::memory_order order = traits_type::read_modify_write_order) noexcept -> value_type
    {
        return value_.fetch_add(1, order) + 1;
    }

    /// Adds an arbitrary delta and returns the updated sequence value.
    [[nodiscard]] auto add_and_get(
        value_type delta,
        std::memory_order order = traits_type::read_modify_write_order) noexcept -> value_type
    {
        return value_.fetch_add(delta, order) + delta;
    }

private:
    alignas(destructive_interference_size) std::atomic<value_type> value_;
};

} // namespace disruptor::core

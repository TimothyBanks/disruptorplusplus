#pragma once

#include "disruptor/core/exceptions.hpp"
#include "disruptor/core/wait_strategy.hpp"

#include <atomic>
#include <span>

namespace disruptor::wait_strategies {

struct blocking_wait_strategy {
  /// Returns the highest available sequence without spinning once dependencies
  /// are visible.
  template <typename Sequence>
  [[nodiscard]] auto wait(typename Sequence::value_type requested_sequence,
                          const Sequence& cursor,
                          std::span<const Sequence* const> dependencies,
                          const std::atomic_bool& alerted) const ->
      typename Sequence::value_type {
    if (alerted.load(std::memory_order_acquire)) {
      throw disruptor::core::alert_exception{};
    }

    const auto available =
        disruptor::core::minimum_available_sequence(cursor, dependencies);
    return available < requested_sequence ? requested_sequence - 1 : available;
  }

  /// Wakes blocked waiters when a producer publishes or a barrier changes
  /// state.
  void signal_all_when_blocking() const noexcept {}
};

}  // namespace disruptor::wait_strategies

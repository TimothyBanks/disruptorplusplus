#pragma once

#include <atomic>
#include <disruptor/core/exceptions.hpp>
#include <disruptor/core/wait_strategy.hpp>
#include <span>
#include <thread>

namespace disruptor::wait_strategies {

struct busy_spin_wait_strategy : disruptor::core::no_blocking_waiters
{
  /// Spins until the requested sequence becomes available or the barrier is
  /// alerted.
  template<typename Sequence>
  [[nodiscard]] auto wait(Sequence::value_type requested_sequence,
                          const Sequence& cursor,
                          std::span<const Sequence* const> dependencies,
                          const std::atomic_bool& alerted) const
    -> Sequence::value_type
  {
    while (true) {
      disruptor::core::throw_if_alerted(alerted);

      const auto available =
        disruptor::core::minimum_available_sequence(cursor, dependencies);
      if (available >= requested_sequence) {
        return available;
      }

      std::this_thread::yield();
    }
  }
};

} // namespace disruptor::wait_strategies

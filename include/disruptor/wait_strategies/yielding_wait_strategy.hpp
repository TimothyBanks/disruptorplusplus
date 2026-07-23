#pragma once

#include <atomic>
#include <disruptor/core/exceptions.hpp>
#include <disruptor/core/wait_strategy.hpp>
#include <span>
#include <thread>

namespace disruptor::wait_strategies {

struct yielding_wait_strategy : disruptor::core::no_blocking_waiters
{
  /// Performs a single availability check and yields if the requested sequence
  /// is not ready.
  template<typename Sequence>
  [[nodiscard]] auto wait(Sequence::value_type requested_sequence,
                          const Sequence& cursor,
                          std::span<const Sequence* const> dependencies,
                          const std::atomic_bool& alerted) const
    -> Sequence::value_type
  {
    disruptor::core::throw_if_alerted(alerted);
    const auto available = disruptor::core::available_or_previous(
      requested_sequence, cursor, dependencies);
    if (available < requested_sequence) {
      std::this_thread::yield();
    }

    return available;
  }
};

} // namespace disruptor::wait_strategies

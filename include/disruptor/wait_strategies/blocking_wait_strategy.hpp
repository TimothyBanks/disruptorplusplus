#pragma once

#include <atomic>
#include <disruptor/core/exceptions.hpp>
#include <disruptor/core/wait_strategy.hpp>
#include <span>

namespace disruptor::wait_strategies {

struct blocking_wait_strategy : disruptor::core::no_blocking_waiters
{
  /// Returns the highest available sequence without spinning once dependencies
  /// are visible.
  template<typename Sequence>
  [[nodiscard]] auto wait(Sequence::value_type requested_sequence,
                          const Sequence& cursor,
                          std::span<const Sequence* const> dependencies,
                          const std::atomic_bool& alerted) const
    -> Sequence::value_type
  {
    disruptor::core::throw_if_alerted(alerted);
    return disruptor::core::available_or_previous(
      requested_sequence, cursor, dependencies);
  }
};

} // namespace disruptor::wait_strategies

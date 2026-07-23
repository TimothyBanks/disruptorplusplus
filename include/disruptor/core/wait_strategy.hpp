#pragma once

#include <algorithm>
#include <atomic>
#include <disruptor/core/exceptions.hpp>
#include <disruptor/core/sequence.hpp>
#include <span>

namespace disruptor::core {

/// Returns the minimum available sequence across the cursor and any
/// dependencies.
template<typename Sequence>
[[nodiscard]] inline auto
minimum_available_sequence(const Sequence& cursor,
                           std::span<const Sequence* const> dependencies)
  -> Sequence::value_type
{
  auto minimum = cursor.value();
  for (const auto* dependency : dependencies) {
    if (dependency) {
      minimum = std::min(minimum, dependency->value());
    }
  }
  return minimum;
}

inline void
throw_if_alerted(const std::atomic_bool& alerted)
{
  if (alerted.load(std::memory_order_acquire)) {
    throw alert_exception{};
  }
}

template<typename Sequence>
[[nodiscard]] inline auto
available_or_previous(typename Sequence::value_type requested_sequence,
                      const Sequence& cursor,
                      std::span<const Sequence* const> dependencies)
  -> Sequence::value_type
{
  const auto available = minimum_available_sequence(cursor, dependencies);
  return available < requested_sequence ? requested_sequence - 1 : available;
}

struct no_blocking_waiters
{
  void signal_all_when_blocking() const noexcept {}
};

} // namespace disruptor::core

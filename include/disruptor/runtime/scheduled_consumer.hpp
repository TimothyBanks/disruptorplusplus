#pragma once

#include <cstddef>
#include <disruptor/runtime/thread_policy.hpp>
#include <functional>
#include <string>

namespace disruptor::runtime {

/// Describes a resumable consumer task that can be driven by a shared runtime
/// pool instead of owning a dedicated thread.
struct scheduled_consumer
{
  /// Human-readable name used for diagnostics and scheduler inspection.
  std::string name;
  /// Optional placement preferences for this logical consumer.
  thread_policy thread{};
  /// Returns an estimate of immediately runnable events for this consumer.
  std::function<std::size_t()> backlog;
  /// Processes up to the requested number of events and returns how many were
  /// actually processed.
  std::function<std::size_t(std::size_t)> run_batch;
  /// Requests an immediate halt for this logical consumer.
  std::function<void()> halt;
};

} // namespace disruptor::runtime

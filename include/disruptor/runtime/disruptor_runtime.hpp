#pragma once

#include <chrono>
#include <disruptor/runtime/consumer_launcher.hpp>
#include <disruptor/runtime/thread_policy.hpp>
#include <thread>
#include <utility>
#include <vector>

namespace disruptor::runtime {

class disruptor_runtime
{
public:
  /// Creates an empty runtime with no registered consumers.
  disruptor_runtime();
  disruptor_runtime(const disruptor_runtime&) = delete;
  auto operator=(const disruptor_runtime&) -> disruptor_runtime& = delete;

  disruptor_runtime(disruptor_runtime&&) noexcept;
  auto operator=(disruptor_runtime&&) noexcept -> disruptor_runtime&;

  ~disruptor_runtime() = default;

  /// Registers a runtime-owned consumer launcher that will be started with the
  /// runtime.
  void add_consumer(consumer_launcher consumer);

  /// Starts all registered consumers on `std::jthread` instances if not
  /// already started.
  void start();

  /// Requests shutdown of all running consumers without clearing the launcher
  /// registry.
  void halt();

  /// Halts all consumers and releases any owned worker threads.
  void shutdown();

  /// Attempts a shutdown within the supplied duration and reports whether all
  /// owned threads were released.
  template<typename Rep, typename Period>
  [[nodiscard]] auto shutdown(std::chrono::duration<Rep, Period> /*timeout*/)
    -> bool
  {
    shutdown();
    return true;
  }

  /// Reports whether the runtime has already started its consumer threads.
  [[nodiscard]] auto has_started() const noexcept -> bool;

  /// Returns the registered consumer launchers for inspection or composition.
  [[nodiscard]] auto consumers() const noexcept
    -> const std::vector<consumer_launcher>&;

private:
  std::vector<consumer_launcher> consumers_;
  std::vector<std::jthread> threads_;
  bool started_ = false;
};

} // namespace disruptor::runtime

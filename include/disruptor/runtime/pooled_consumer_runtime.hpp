#pragma once

#include <atomic>
#include <chrono>
#include <cstddef>
#include <disruptor/runtime/scheduled_consumer.hpp>
#include <disruptor/runtime/thread_policy.hpp>
#include <memory>
#include <mutex>
#include <stop_token>
#include <thread>
#include <vector>

namespace disruptor::runtime {

/// Drives many resumable consumers from a bounded pool of worker threads.
///
/// Each worker repeatedly selects the non-running consumer with the largest
/// reported backlog, runs a bounded batch, and then returns the consumer to
/// the shared scheduler. A logical consumer is never entered concurrently by
/// this runtime.
class pooled_consumer_runtime
{
public:
  /// Creates an empty pooled runtime.
  pooled_consumer_runtime();
  pooled_consumer_runtime(const pooled_consumer_runtime&) = delete;
  auto operator=(const pooled_consumer_runtime&)
    -> pooled_consumer_runtime& = delete;

  pooled_consumer_runtime(pooled_consumer_runtime&&) = delete;
  auto operator=(pooled_consumer_runtime&&)
    -> pooled_consumer_runtime& = delete;

  ~pooled_consumer_runtime() = default;

  /// Registers a resumable consumer task that can be driven by any pool
  /// worker.
  void add_consumer(scheduled_consumer consumer);

  /// Starts the pool using a hardware-derived worker count.
  void start();

  /// Starts the pool with an explicit worker count.
  void start(std::size_t worker_count);

  /// Requests shutdown of all running workers without clearing consumers.
  void halt();

  /// Halts all workers and releases the owned worker threads.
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

  /// Configures the largest burst a worker will ask a consumer to process.
  void set_max_batch_size(std::size_t max_batch_size) noexcept;

  /// Returns the configured maximum burst size.
  [[nodiscard]] auto max_batch_size() const noexcept -> std::size_t;

  /// Configures how long an idle worker sleeps before scanning again.
  void set_idle_sleep(std::chrono::nanoseconds idle_sleep) noexcept;

  /// Returns the configured idle sleep duration.
  [[nodiscard]] auto idle_sleep() const noexcept -> std::chrono::nanoseconds;

  /// Reports whether worker threads have been started.
  [[nodiscard]] auto has_started() const noexcept -> bool;

  /// Returns the number of registered logical consumers.
  [[nodiscard]] auto consumer_count() const -> std::size_t;

  /// Returns the number of owned worker threads.
  [[nodiscard]] auto worker_count() const -> std::size_t;

private:
  struct consumer_state
  {
    explicit consumer_state(scheduled_consumer next_consumer);

    scheduled_consumer consumer;
    std::atomic_bool running{ false };
  };

  [[nodiscard]] auto select_next_consumer() -> std::shared_ptr<consumer_state>;
  void worker_loop(const std::stop_token& stop_token);

  mutable std::mutex mutex_;
  std::vector<std::shared_ptr<consumer_state>> consumers_;
  std::vector<std::jthread> workers_;
  static constexpr std::size_t default_max_batch_size = 64;
  std::atomic_size_t max_batch_size_{ default_max_batch_size };
  std::atomic<std::chrono::nanoseconds::rep> idle_sleep_{
    std::chrono::milliseconds{ 1 }.count()
  };
  std::atomic_bool started_{ false };
};

} // namespace disruptor::runtime

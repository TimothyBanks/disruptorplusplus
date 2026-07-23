#include <disruptor/runtime/pooled_consumer_runtime.hpp>

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <utility>

namespace disruptor::runtime {

pooled_consumer_runtime::consumer_state::consumer_state(
  scheduled_consumer next_consumer)
  : consumer{ std::move(next_consumer) }
{
}

pooled_consumer_runtime::pooled_consumer_runtime() = default;

void
pooled_consumer_runtime::add_consumer(scheduled_consumer consumer)
{
  std::scoped_lock lock{ mutex_ };
  if (started_.load(std::memory_order_acquire)) {
    throw std::logic_error{
      "cannot add a pooled consumer after the runtime has started"
    };
  }

  consumers_.push_back(std::make_shared<consumer_state>(std::move(consumer)));
}

void
pooled_consumer_runtime::start()
{
  const auto hardware_count = std::thread::hardware_concurrency();
  start(hardware_count == 0 ? 1 : hardware_count);
}

void
pooled_consumer_runtime::start(std::size_t worker_count)
{
  if (worker_count == 0) {
    throw std::invalid_argument{ "worker_count must be greater than zero" };
  }

  auto lock = std::scoped_lock{ mutex_ };
  if (started_.load(std::memory_order_acquire)) {
    return;
  }

  workers_.clear();
  workers_.reserve(worker_count);

  for (auto index = 0UZ; index < worker_count; ++index) {
    workers_.emplace_back(
      [this](const std::stop_token& stop_token) { worker_loop(stop_token); });
  }

  started_.store(true, std::memory_order_release);
}

void
pooled_consumer_runtime::halt()
{
  auto consumers = std::vector<std::shared_ptr<consumer_state>>{};

  {
    auto lock = std::scoped_lock{ mutex_ };
    consumers = consumers_;
    for (auto& worker : workers_) {
      worker.request_stop();
    }
    started_.store(false, std::memory_order_release);
  }

  for (auto& state : consumers) {
    if (state->consumer.halt) {
      state->consumer.halt();
    }
  }
}

void
pooled_consumer_runtime::shutdown()
{
  halt();

  auto lock = std::scoped_lock{ mutex_ };
  workers_.clear();
}

void
pooled_consumer_runtime::set_max_batch_size(std::size_t max_batch_size) noexcept
{
  max_batch_size_.store(std::max<std::size_t>(1, max_batch_size),
                        std::memory_order_release);
}

auto
pooled_consumer_runtime::max_batch_size() const noexcept -> std::size_t
{
  return max_batch_size_.load(std::memory_order_acquire);
}

void
pooled_consumer_runtime::set_idle_sleep(
  std::chrono::nanoseconds idle_sleep) noexcept
{
  const auto clamped = std::max(std::chrono::nanoseconds::zero(), idle_sleep);
  idle_sleep_.store(clamped.count(), std::memory_order_release);
}

auto
pooled_consumer_runtime::idle_sleep() const noexcept -> std::chrono::nanoseconds
{
  return std::chrono::nanoseconds{ idle_sleep_.load(
    std::memory_order_acquire) };
}

auto
pooled_consumer_runtime::has_started() const noexcept -> bool
{
  return started_.load(std::memory_order_acquire);
}

auto
pooled_consumer_runtime::consumer_count() const -> std::size_t
{
  auto lock = std::scoped_lock{ mutex_ };
  return consumers_.size();
}

auto
pooled_consumer_runtime::worker_count() const -> std::size_t
{
  auto lock = std::scoped_lock{ mutex_ };
  return workers_.size();
}

auto
pooled_consumer_runtime::select_next_consumer()
  -> std::shared_ptr<consumer_state>
{
  auto consumers = std::vector<std::shared_ptr<consumer_state>>{};
  {
    auto lock = std::scoped_lock{ mutex_ };
    consumers = consumers_;
  }

  auto selected = std::shared_ptr<consumer_state>{};
  auto selected_backlog = 0UZ;

  for (auto& state : consumers) {
    if (state->running.load(std::memory_order_acquire) ||
        !state->consumer.backlog || !state->consumer.run_batch) {
      continue;
    }

    const auto backlog = state->consumer.backlog();
    if (backlog > selected_backlog) {
      selected = state;
      selected_backlog = backlog;
    }
  }

  if (!selected) {
    return {};
  }

  auto expected = false;
  if (!selected->running.compare_exchange_strong(
        expected, true, std::memory_order_acq_rel, std::memory_order_acquire)) {
    return {};
  }

  return selected;
}

void
pooled_consumer_runtime::worker_loop(const std::stop_token& stop_token)
{
  while (!stop_token.stop_requested()) {
    auto state = select_next_consumer();
    if (!state) {
      std::this_thread::sleep_for(idle_sleep());
      continue;
    }

    const auto clear_running = [&state] {
      state->running.store(false, std::memory_order_release);
    };

    try {
      const auto processed = state->consumer.run_batch(max_batch_size());
      clear_running();

      if (processed == 0) {
        std::this_thread::sleep_for(idle_sleep());
      }
    } catch (...) {
      clear_running();
      throw;
    }
  }
}

} // namespace disruptor::runtime

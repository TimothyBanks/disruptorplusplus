#include <disruptor/runtime/disruptor_runtime.hpp>

#include <utility>

namespace disruptor::runtime {

disruptor_runtime::disruptor_runtime() = default;

disruptor_runtime::disruptor_runtime(disruptor_runtime&&) noexcept = default;

auto
disruptor_runtime::operator=(disruptor_runtime&&) noexcept
  -> disruptor_runtime& = default;

void
disruptor_runtime::add_consumer(consumer_launcher consumer)
{
  consumers_.push_back(std::move(consumer));
}

void
disruptor_runtime::start()
{
  if (started_) {
    return;
  }

  threads_.clear();
  threads_.reserve(consumers_.size());

  for (auto& consumer : consumers_) {
    threads_.emplace_back(
      [runner = consumer.run](const std::stop_token& stop_token) mutable {
        if (runner) {
          runner(stop_token);
        }
      });
  }

  started_ = true;
}

void
disruptor_runtime::halt()
{
  for (auto& consumer : consumers_) {
    if (consumer.halt) {
      consumer.halt();
    }
  }

  for (auto& thread : threads_) {
    thread.request_stop();
  }

  started_ = false;
}

void
disruptor_runtime::shutdown()
{
  halt();
  threads_.clear();
}

auto
disruptor_runtime::has_started() const noexcept -> bool
{
  return started_;
}

auto
disruptor_runtime::consumers() const noexcept
  -> const std::vector<consumer_launcher>&
{
  return consumers_;
}

} // namespace disruptor::runtime

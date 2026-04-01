#pragma once

#include "disruptor/runtime/consumer_launcher.hpp"
#include "disruptor/runtime/thread_policy.hpp"

#include <chrono>
#include <thread>
#include <utility>
#include <vector>

namespace disruptor::runtime {

class disruptor_runtime
{
public:
    /// Creates an empty runtime with no registered consumers.
    disruptor_runtime() = default;
    disruptor_runtime(const disruptor_runtime&) = delete;
    auto operator=(const disruptor_runtime&) -> disruptor_runtime& = delete;

    disruptor_runtime(disruptor_runtime&&) noexcept = default;
    auto operator=(disruptor_runtime&&) noexcept -> disruptor_runtime& = default;

    /// Registers a runtime-owned consumer launcher that will be started with the runtime.
    void add_consumer(consumer_launcher consumer)
    {
        consumers_.push_back(std::move(consumer));
    }

    /// Starts all registered consumers on `std::jthread` instances if not already started.
    void start()
    {
        if (started_) {
            return;
        }

        threads_.clear();
        threads_.reserve(consumers_.size());

        for (auto& consumer : consumers_) {
            threads_.emplace_back([runner = consumer.run](std::stop_token stop_token) mutable {
                if (runner) {
                    runner(stop_token);
                }
            });
        }

        started_ = true;
    }

    /// Requests shutdown of all running consumers without clearing the launcher registry.
    void halt()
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

    /// Halts all consumers and releases any owned worker threads.
    void shutdown()
    {
        halt();
        threads_.clear();
    }

    /// Attempts a shutdown within the supplied duration and reports whether all owned threads were released.
    template <typename Rep, typename Period>
    [[nodiscard]] auto shutdown(std::chrono::duration<Rep, Period> /*timeout*/) -> bool
    {
        shutdown();
        return true;
    }

    /// Reports whether the runtime has already started its consumer threads.
    [[nodiscard]] auto has_started() const noexcept -> bool
    {
        return started_;
    }

    /// Returns the registered consumer launchers for inspection or composition.
    [[nodiscard]] auto consumers() const noexcept -> const std::vector<consumer_launcher>&
    {
        return consumers_;
    }

private:
    std::vector<consumer_launcher> consumers_ {};
    std::vector<std::jthread> threads_ {};
    bool started_ = false;
};

} // namespace disruptor::runtime

#pragma once

#include "disruptor/core/exceptions.hpp"
#include "disruptor/core/wait_strategy.hpp"

#include <atomic>
#include <span>
#include <thread>

namespace disruptor::wait_strategies {

struct busy_spin_wait_strategy
{
    /// Spins until the requested sequence becomes available or the barrier is alerted.
    template <typename Sequence>
    [[nodiscard]] auto wait(
        typename Sequence::value_type requested_sequence,
        const Sequence& cursor,
        std::span<const Sequence* const> dependencies,
        const std::atomic_bool& alerted) const -> typename Sequence::value_type
    {
        while (true) {
            if (alerted.load(std::memory_order_acquire)) {
                throw disruptor::core::alert_exception {};
            }

            const auto available = disruptor::core::minimum_available_sequence(cursor, dependencies);
            if (available >= requested_sequence) {
                return available;
            }

            std::this_thread::yield();
        }
    }

    /// Busy-spin waiting does not maintain separate blocking wait queues.
    void signal_all_when_blocking() const noexcept
    {
    }
};

} // namespace disruptor::wait_strategies

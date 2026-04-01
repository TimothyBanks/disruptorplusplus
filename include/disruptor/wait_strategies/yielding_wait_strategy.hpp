#pragma once

#include "disruptor/core/exceptions.hpp"
#include "disruptor/core/wait_strategy.hpp"

#include <atomic>
#include <span>
#include <thread>

namespace disruptor::wait_strategies {

struct yielding_wait_strategy
{
    /// Performs a single availability check and yields if the requested sequence is not ready.
    template <typename Sequence>
    [[nodiscard]] auto wait(
        typename Sequence::value_type requested_sequence,
        const Sequence& cursor,
        std::span<const Sequence* const> dependencies,
        const std::atomic_bool& alerted) const -> typename Sequence::value_type
    {
        if (alerted.load(std::memory_order_acquire)) {
            throw disruptor::core::alert_exception {};
        }

        const auto available = disruptor::core::minimum_available_sequence(cursor, dependencies);
        if (available < requested_sequence) {
            std::this_thread::yield();
            return requested_sequence - 1;
        }

        return available;
    }

    /// Yielding waits do not maintain separate blocking wait queues.
    void signal_all_when_blocking() const noexcept
    {
    }
};

} // namespace disruptor::wait_strategies

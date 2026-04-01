#pragma once

#include "disruptor/core/exceptions.hpp"
#include "disruptor/core/sequence_barrier_traits.hpp"
#include "disruptor/wait_strategies/blocking_wait_strategy.hpp"

#include <atomic>
#include <span>
#include <utility>
#include <vector>

namespace disruptor::core {

template <
    typename WaitStrategy = wait_strategies::blocking_wait_strategy,
    typename Traits = default_sequence_barrier_traits<>>
class sequence_barrier
{
public:
    using wait_strategy_type = WaitStrategy;
    using sequence_type = typename Traits::sequence_type;
    using value_type = typename sequence_type::value_type;

    /// Creates a barrier over the cursor and any dependent consumer sequences.
    explicit sequence_barrier(
        const sequence_type& cursor,
        std::vector<const sequence_type*> dependencies = {},
        wait_strategy_type wait_strategy = {})
        : cursor_(&cursor),
          dependencies_(std::move(dependencies)),
          wait_strategy_(std::move(wait_strategy))
    {
    }

    /// Waits until the requested sequence is visible or a strategy-specific limit is hit.
    [[nodiscard]] auto wait_for(value_type requested_sequence) -> value_type
    {
        check_alert();
        return wait_strategy_.template wait<sequence_type>(
            requested_sequence,
            *cursor_,
            dependency_span(),
            alerted_);
    }

    /// Returns the current published cursor tracked by this barrier.
    [[nodiscard]] auto cursor() const noexcept -> value_type
    {
        return cursor_->value();
    }

    /// Reports whether the barrier is currently in the alerted state.
    [[nodiscard]] auto is_alerted() const noexcept -> bool
    {
        return alerted_.load(std::memory_order_acquire);
    }

    /// Alerts waiters so processors can observe a stop or state-transition request.
    void alert() noexcept
    {
        alerted_.store(true, std::memory_order_release);
        wait_strategy_.signal_all_when_blocking();
    }

    /// Clears the alert flag so waiting can resume.
    void clear_alert() noexcept
    {
        alerted_.store(false, std::memory_order_release);
    }

    /// Throws if the barrier is currently alerted.
    void check_alert() const
    {
        if (is_alerted()) {
            throw alert_exception {};
        }
    }

    /// Returns the dependent sequences this barrier also waits on.
    [[nodiscard]] auto dependencies() const noexcept -> std::span<const sequence_type* const>
    {
        return dependency_span();
    }

private:
    /// Exposes the dependency storage as a span for wait-strategy consumption.
    [[nodiscard]] auto dependency_span() const noexcept -> std::span<const sequence_type* const>
    {
        return { dependencies_.data(), dependencies_.size() };
    }

    const sequence_type* cursor_ = nullptr;
    std::vector<const sequence_type*> dependencies_ {};
    wait_strategy_type wait_strategy_ {};
    std::atomic_bool alerted_ { false };
};

template <
    typename WaitStrategy = wait_strategies::blocking_wait_strategy,
    typename Traits = default_sequence_barrier_traits<>>
using processing_sequence_barrier = sequence_barrier<WaitStrategy, Traits>;

} // namespace disruptor::core

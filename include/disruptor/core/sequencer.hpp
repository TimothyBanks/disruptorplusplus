#pragma once

#include "disruptor/core/exceptions.hpp"
#include "disruptor/core/producer_policy.hpp"
#include "disruptor/core/sequence_barrier.hpp"
#include "disruptor/core/sequencer_traits.hpp"
#include "disruptor/wait_strategies/blocking_wait_strategy.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace disruptor::core {

template <
    typename ProducerPolicy,
    typename WaitStrategy = wait_strategies::blocking_wait_strategy,
    typename Traits = default_sequencer_traits<>>
class sequencer
{
public:
    using producer_policy_type = ProducerPolicy;
    using wait_strategy_type = WaitStrategy;
    using traits_type = Traits;
    using sequence_type = typename traits_type::sequence_type;
    using size_type = typename traits_type::size_type;
    using value_type = typename sequence_type::value_type;
    using barrier_type = sequence_barrier<wait_strategy_type, default_sequence_barrier_traits<sequence_type>>;

    /// Creates a sequencer for a fixed-size ring using the supplied wait strategy.
    explicit sequencer(size_type buffer_size, wait_strategy_type wait_strategy = {})
        : buffer_size_(buffer_size),
          wait_strategy_(std::move(wait_strategy))
    {
        if (buffer_size_ == 0) {
            throw std::invalid_argument("buffer_size must be greater than zero");
        }
    }

    /// Returns the configured ring size this sequencer manages.
    [[nodiscard]] auto buffer_size() const noexcept -> size_type
    {
        return buffer_size_;
    }

    /// Returns the highest published sequence visible to consumers.
    [[nodiscard]] auto cursor() const noexcept -> value_type
    {
        return cursor_.value();
    }

    /// Returns the most recently claimed sequence, even if it has not been published yet.
    [[nodiscard]] auto claim_sequence() const noexcept -> value_type
    {
        return claimed_.value(std::memory_order_relaxed);
    }

    /// Force-claims a specific sequence, typically for controlled initialization paths.
    void claim(value_type sequence) noexcept
    {
        claimed_.set(sequence, std::memory_order_relaxed);
    }

    /// Claims a single slot and returns its sequence number.
    [[nodiscard]] auto next() -> value_type
    {
        return next(1);
    }

    /// Claims a contiguous batch of slots and returns the highest claimed sequence.
    [[nodiscard]] auto next(size_type n) -> value_type
    {
        if (n == 0 || n > traits_type::max_batch_size) {
            throw std::invalid_argument("invalid batch size requested from sequencer");
        }

        return claimed_.add_and_get(static_cast<value_type>(n));
    }

    /// Attempts to claim a single slot without blocking.
    [[nodiscard]] auto try_next() -> value_type
    {
        return try_next(1);
    }

    /// Attempts to claim a batch of slots and throws if capacity is exhausted.
    [[nodiscard]] auto try_next(size_type n) -> value_type
    {
        if (!has_available_capacity(n)) {
            throw insufficient_capacity {};
        }

        return next(n);
    }

    /// Reports whether the given sequence has already been published.
    [[nodiscard]] auto is_available(value_type sequence) const noexcept -> bool
    {
        return sequence <= cursor();
    }

    /// Publishes a single sequence so consumers can observe it.
    void publish(value_type sequence) noexcept
    {
        cursor_.set(sequence);
        wait_strategy_.signal_all_when_blocking();
    }

    /// Publishes a contiguous range by advancing visibility to the high watermark.
    void publish(value_type /*lo*/, value_type hi) noexcept
    {
        publish(hi);
    }

    /// Returns whether the requested capacity is currently free.
    [[nodiscard]] auto has_available_capacity(size_type required_capacity) const noexcept -> bool
    {
        return remaining_capacity() >= required_capacity;
    }

    /// Estimates how many slots remain before the ring would wrap the slowest consumer.
    [[nodiscard]] auto remaining_capacity() const noexcept -> size_type
    {
        const auto minimum_sequence = get_minimum_sequence();
        const auto claimed = claim_sequence();
        const auto consumed = claimed - minimum_sequence;

        if (consumed < 0) {
            return buffer_size_;
        }

        const auto used = static_cast<size_type>(consumed);
        return used >= buffer_size_ ? 0 : buffer_size_ - used;
    }

    /// Adds a single consumer sequence to the gating set used for wrap protection.
    void add_gating_sequence(sequence_type& gating_sequence)
    {
        gating_sequences_.push_back(&gating_sequence);
    }

    /// Adds multiple consumer sequences to the gating set in one call.
    void add_gating_sequences(const std::vector<sequence_type*>& gating_sequences)
    {
        gating_sequences_.insert(
            gating_sequences_.end(),
            gating_sequences.begin(),
            gating_sequences.end());
    }

    /// Removes a consumer sequence from the gating set and reports whether it was present.
    [[nodiscard]] auto remove_gating_sequence(sequence_type& gating_sequence) -> bool
    {
        const auto before = gating_sequences_.size();
        gating_sequences_.erase(
            std::remove(gating_sequences_.begin(), gating_sequences_.end(), &gating_sequence),
            gating_sequences_.end());
        return gating_sequences_.size() != before;
    }

    /// Returns the minimum gating sequence, or the cursor if no gating sequences exist.
    [[nodiscard]] auto get_minimum_sequence() const noexcept -> value_type
    {
        if (gating_sequences_.empty()) {
            return cursor();
        }

        auto minimum = gating_sequences_.front()->value();
        for (const auto* gating_sequence : gating_sequences_) {
            minimum = std::min(minimum, gating_sequence->value());
        }
        return minimum;
    }

    /// Computes the highest safely consumable sequence in the requested range.
    [[nodiscard]] auto get_highest_published_sequence(
        value_type next_sequence,
        value_type available_sequence) const noexcept -> value_type
    {
        return std::max(next_sequence - 1, std::min(available_sequence, cursor()));
    }

    /// Creates a sequence barrier that tracks the cursor and optional dependencies.
    [[nodiscard]] auto new_barrier(
        std::vector<const sequence_type*> sequences_to_track = {}) const -> barrier_type
    {
        return barrier_type(cursor_, std::move(sequences_to_track), wait_strategy_);
    }

    /// Returns the current list of gating sequences attached to the sequencer.
    [[nodiscard]] auto gating_sequences() const noexcept -> const std::vector<sequence_type*>&
    {
        return gating_sequences_;
    }

private:
    size_type buffer_size_ = 0;
    wait_strategy_type wait_strategy_ {};
    sequence_type cursor_ {};
    sequence_type claimed_ {};
    std::vector<sequence_type*> gating_sequences_ {};
};

} // namespace disruptor::core

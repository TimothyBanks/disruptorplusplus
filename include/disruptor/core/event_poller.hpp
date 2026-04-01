#pragma once

#include "disruptor/core/fixed_sequence_group.hpp"
#include "disruptor/core/poll_state.hpp"

#include <functional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace disruptor::core {

/// Describes a callable that consumes polled events and decides whether polling should continue.
template <typename Handler, typename Event, typename SequenceValue>
concept poll_handler =
    requires(Handler& handler, Event& event, SequenceValue sequence, bool end_of_batch)
    {
        { std::invoke(handler, event, sequence, end_of_batch) } -> std::convertible_to<bool>;
    };

template <
    typename DataProvider,
    typename Sequencer,
    typename Sequence = typename Sequencer::sequence_type>
class event_poller
{
public:
    using data_provider_type = DataProvider;
    using sequencer_type = Sequencer;
    using sequence_type = Sequence;
    using event_type = typename data_provider_type::event_type;
    using value_type = typename sequence_type::value_type;

    /// Creates a poller that reads from the data provider and gates on the supplied sequences.
    event_poller(
        data_provider_type& data_provider,
        sequencer_type& sequencer,
        std::vector<const sequence_type*> gating_sequences = {})
        : data_provider_(&data_provider),
          sequencer_(&sequencer),
          gating_group_(std::move(gating_sequences))
    {
    }

    /// Polls currently available events until the handler stops or the batch is exhausted.
    template <typename Handler>
    requires poll_handler<Handler, event_type, value_type>
    [[nodiscard]] auto poll(Handler&& handler) -> poll_state
    {
        const auto current_sequence = sequence_.value();
        auto next_sequence = current_sequence + 1;

        const auto gating_value = minimum_gating_sequence();
        const auto available_sequence =
            sequencer_->get_highest_published_sequence(next_sequence, gating_value);

        if (next_sequence <= available_sequence) {
            auto processed_sequence = current_sequence;

            try {
                do {
                    auto& event = data_provider_->get(next_sequence);
                    const auto process_next = std::invoke(
                        std::forward<Handler>(handler),
                        event,
                        next_sequence,
                        next_sequence == available_sequence);

                    processed_sequence = next_sequence;
                    ++next_sequence;

                    if (!process_next) {
                        break;
                    }
                } while (next_sequence <= available_sequence);
            } catch (...) {
                sequence_.set(processed_sequence);
                throw;
            }

            sequence_.set(processed_sequence);
            return poll_state::processing;
        }

        if (sequencer_->cursor() >= next_sequence) {
            return poll_state::gating;
        }

        return poll_state::idle;
    }

    /// Returns the poller's own progress-tracking sequence.
    [[nodiscard]] auto sequence() noexcept -> sequence_type&
    {
        return sequence_;
    }

    /// Returns the poller's own progress-tracking sequence.
    [[nodiscard]] auto sequence() const noexcept -> const sequence_type&
    {
        return sequence_;
    }

    /// Returns the sequences that currently gate forward polling progress.
    [[nodiscard]] auto gating_sequences() const noexcept -> std::span<const sequence_type* const>
    {
        return gating_group_.sequences();
    }

private:
    /// Collapses the gating configuration down to the minimum sequence value.
    [[nodiscard]] auto minimum_gating_sequence() const noexcept -> value_type
    {
        const auto group_value = gating_group_.value();
        return group_value == sequence_type::initial_value ? sequencer_->cursor() : group_value;
    }

    data_provider_type* data_provider_ = nullptr;
    sequencer_type* sequencer_ = nullptr;
    sequence_type sequence_ {};
    fixed_sequence_group<sequence_type> gating_group_ {};
};

} // namespace disruptor::core

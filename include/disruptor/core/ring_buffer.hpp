#pragma once

#include <bit>
#include <cstddef>
#include <disruptor/core/event_poller.hpp>
#include <disruptor/core/exceptions.hpp>
#include <disruptor/core/multi_producer_sequencer.hpp>
#include <disruptor/core/producer_mode.hpp>
#include <disruptor/core/ring_buffer_claim_token.hpp>
#include <disruptor/core/ring_buffer_traits.hpp>
#include <disruptor/core/single_producer_sequencer.hpp>
#include <disruptor/event_translator.hpp>
#include <functional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

namespace disruptor::core {

template<typename Event,
         typename Sequencer = multi_producer_sequencer<>,
         typename Traits = default_ring_buffer_traits<Event>>
class ring_buffer
{
public:
  using event_type = Event;
  using sequencer_type = Sequencer;
  using traits_type = Traits;
  using size_type = traits_type::size_type;
  using sequence_type = sequencer_type::sequence_type;
  using sequence_value_type = sequence_type::value_type;
  using barrier_type = sequencer_type::barrier_type;
  using event_poller_type =
    event_poller<ring_buffer, sequencer_type, sequence_type>;
  using event_factory = std::function<event_type()>;
  using claim_token = ring_buffer_claim_token<ring_buffer>;

  /// Creates a preallocated ring buffer with the requested size and sequencing
  /// policy.
  explicit ring_buffer(event_factory factory,
                       size_type buffer_size,
                       sequencer_type::wait_strategy_type wait_strategy = {})
    : index_mask_{ validate_buffer_size(buffer_size) - 1 }
    , entries_{ buffer_size }
    , sequencer_{ buffer_size, std::move(wait_strategy) }
  {
    fill(std::move(factory));
  }

  /// Creates a ring buffer specialized for single-producer publication.
  template<typename WaitStrategy = wait_strategies::blocking_wait_strategy>
  [[nodiscard]] static auto create_single_producer(
    event_factory factory,
    size_type buffer_size,
    WaitStrategy wait_strategy = {})
    -> ring_buffer<event_type,
                   single_producer_sequencer<WaitStrategy>,
                   traits_type>
  {
    return create_with_sequencer<single_producer_sequencer<WaitStrategy>>(
      std::move(factory), buffer_size, std::move(wait_strategy));
  }

  /// Creates a ring buffer specialized for multi-producer publication.
  template<typename WaitStrategy = wait_strategies::blocking_wait_strategy>
  [[nodiscard]] static auto create_multi_producer(
    event_factory factory,
    size_type buffer_size,
    WaitStrategy wait_strategy = {})
    -> ring_buffer<event_type,
                   multi_producer_sequencer<WaitStrategy>,
                   traits_type>
  {
    return create_with_sequencer<multi_producer_sequencer<WaitStrategy>>(
      std::move(factory), buffer_size, std::move(wait_strategy));
  }

  /// Creates a ring buffer using the supplied producer mode.
  template<typename WaitStrategy = wait_strategies::blocking_wait_strategy>
  [[nodiscard]] static auto create(producer_mode mode,
                                   event_factory factory,
                                   size_type buffer_size,
                                   WaitStrategy wait_strategy = {})
    -> std::variant<ring_buffer<event_type,
                                single_producer_sequencer<WaitStrategy>,
                                traits_type>,
                    ring_buffer<event_type,
                                multi_producer_sequencer<WaitStrategy>,
                                traits_type>>
  {
    switch (mode) {
      case producer_mode::single:
        return create_single_producer(
          std::move(factory), buffer_size, std::move(wait_strategy));
      case producer_mode::multi:
      default:
        return create_multi_producer(
          std::move(factory), buffer_size, std::move(wait_strategy));
    }
  }

  /// Returns the number of reusable event slots in the ring.
  [[nodiscard]] auto buffer_size() const noexcept -> size_type
  {
    return entries_.size();
  }

  /// Returns the mutable event stored at the given sequence.
  [[nodiscard]] auto get(sequence_value_type sequence) noexcept -> event_type&
  {
    return entries_[index(sequence)];
  }

  /// Returns the immutable event stored at the given sequence.
  [[nodiscard]] auto get(sequence_value_type sequence) const noexcept
    -> const event_type&
  {
    return entries_[index(sequence)];
  }

  /// Shorthand for `get(sequence)`.
  [[nodiscard]] auto operator[](sequence_value_type sequence) noexcept
    -> event_type&
  {
    return get(sequence);
  }

  /// Shorthand for `get(sequence)` on a const ring buffer.
  [[nodiscard]] auto operator[](sequence_value_type sequence) const noexcept
    -> const event_type&
  {
    return get(sequence);
  }

  /// Claims a single slot and returns its sequence.
  [[nodiscard]] auto next() -> sequence_value_type { return sequencer_.next(); }

  /// Claims a batch of slots and returns the highest claimed sequence.
  [[nodiscard]] auto next(size_type n) -> sequence_value_type
  {
    return sequencer_.next(n);
  }

  /// Attempts to claim a single slot without blocking.
  [[nodiscard]] auto try_next() -> sequence_value_type
  {
    return sequencer_.try_next();
  }

  /// Attempts to claim a batch of slots and throws on insufficient capacity.
  [[nodiscard]] auto try_next(size_type n) -> sequence_value_type
  {
    return sequencer_.try_next(n);
  }

  /// Returns an RAII token for a newly claimed slot.
  [[nodiscard]] auto claim() -> claim_token
  {
    return claim_token{ *this, next() };
  }

  /// Force-claims a sequence and returns the preallocated event stored there.
  [[nodiscard]] auto claim_and_get_preallocated(
    sequence_value_type sequence) noexcept -> event_type&
  {
    sequencer_.claim(sequence);
    return get(sequence);
  }

  /// Reports whether the supplied sequence has already been published.
  [[nodiscard]] auto is_published(sequence_value_type sequence) const noexcept
    -> bool
  {
    return sequencer_.is_available(sequence);
  }

  /// Compatibility synonym for `is_published`.
  [[nodiscard]] auto is_available(sequence_value_type sequence) const noexcept
    -> bool
  {
    return is_published(sequence);
  }

  /// Resets the cursor to a specific sequence for controlled initialization
  /// scenarios.
  void reset_to(sequence_value_type sequence) noexcept
  {
    sequencer_.claim(sequence);
    sequencer_.publish(sequence);
  }

  /// Publishes a single claimed sequence.
  void publish(sequence_value_type sequence) noexcept
  {
    sequencer_.publish(sequence);
  }

  /// Publishes a contiguous range of claimed sequences.
  void publish(sequence_value_type lo, sequence_value_type hi) noexcept
  {
    sequencer_.publish(lo, hi);
  }

  /// Returns the highest published sequence currently visible to consumers.
  [[nodiscard]] auto cursor() const noexcept -> sequence_value_type
  {
    return sequencer_.cursor();
  }

  /// Returns the remaining ring capacity before wrap protection would be
  /// violated.
  [[nodiscard]] auto remaining_capacity() const noexcept -> size_type
  {
    return sequencer_.remaining_capacity();
  }

  /// Compatibility alias for `remaining_capacity()`.
  [[nodiscard]] auto get_remaining_capacity() const noexcept -> size_type
  {
    return remaining_capacity();
  }

  /// Reports whether the requested capacity is presently free.
  [[nodiscard]] auto has_available_capacity(
    size_type required_capacity) const noexcept -> bool
  {
    return sequencer_.has_available_capacity(required_capacity);
  }

  /// Adds a single gating sequence used to protect consumers from overwrite.
  void add_gating_sequence(sequence_type& gating_sequence)
  {
    sequencer_.add_gating_sequence(gating_sequence);
  }

  /// Adds multiple gating sequences in one call.
  void add_gating_sequences(const std::vector<sequence_type*>& gating_sequences)
  {
    sequencer_.add_gating_sequences(gating_sequences);
  }

  /// Adds multiple gating sequences from an initializer list.
  void add_gating_sequences(
    std::initializer_list<sequence_type*> gating_sequences)
  {
    sequencer_.add_gating_sequences(std::vector<sequence_type*>{
      std::begin(gating_sequences), std::end(gating_sequences) });
  }

  /// Removes a gating sequence and reports whether it was present.
  [[nodiscard]] auto remove_gating_sequence(sequence_type& gating_sequence)
    -> bool
  {
    return sequencer_.remove_gating_sequence(gating_sequence);
  }

  /// Returns the slowest gating sequence currently attached to the ring.
  [[nodiscard]] auto get_minimum_gating_sequence() const noexcept
    -> sequence_value_type
  {
    return sequencer_.get_minimum_sequence();
  }

  /// Creates a sequence barrier over the ring cursor and optional
  /// dependencies.
  [[nodiscard]] auto new_barrier(
    std::vector<const sequence_type*> sequences_to_track = {}) const
    -> barrier_type
  {
    return sequencer_.new_barrier(std::move(sequences_to_track));
  }

  /// Creates a sequence barrier over the ring cursor and optional dependency
  /// initializer list.
  [[nodiscard]] auto new_barrier(
    std::initializer_list<const sequence_type*> sequences_to_track) const
    -> barrier_type
  {
    return sequencer_.new_barrier(std::vector<const sequence_type*>{
      std::begin(sequences_to_track), std::end(sequences_to_track) });
  }

  /// Creates a poller for externally managed consumer loops.
  [[nodiscard]] auto new_poller(
    std::vector<const sequence_type*> gating_sequences = {})
    -> event_poller_type
  {
    return event_poller_type{ *this, sequencer_, std::move(gating_sequences) };
  }

  /// Creates a poller using an initializer list of gating sequences.
  [[nodiscard]] auto new_poller(
    std::initializer_list<const sequence_type*> gating_sequences)
    -> event_poller_type
  {
    return event_poller_type{ *this,
                              sequencer_,
                              std::vector<const sequence_type*>{
                                std::begin(gating_sequences),
                                std::end(gating_sequences) } };
  }

  /// Claims, translates, and publishes a single event using the supplied
  /// translator.
  template<typename Translator, typename... Args>
    requires event_translator<Translator,
                              event_type,
                              sequence_value_type,
                              Args...>
  void publish_event(Translator&& translator, Args&&... args)
  {
    auto claimed = claim();
    disruptor::translate_event(std::forward<Translator>(translator),
                               claimed.get(),
                               claimed.sequence(),
                               std::forward<Args>(args)...);
    claimed.publish();
  }

  /// Attempts a one-shot translated publish and returns false if no capacity
  /// is available.
  template<typename Translator, typename... Args>
    requires event_translator<Translator,
                              event_type,
                              sequence_value_type,
                              Args...>
  [[nodiscard]] auto try_publish_event(Translator&& translator, Args&&... args)
    -> bool
  {
    try {
      const auto sequence = try_next();
      disruptor::translate_event(std::forward<Translator>(translator),
                                 get(sequence),
                                 sequence,
                                 std::forward<Args>(args)...);
      publish(sequence);
      return true;
    } catch (const insufficient_capacity&) {
      return false;
    }
  }

  /// Publishes a range of translator objects using one claimed batch.
  template<std::ranges::input_range Translators>
  void publish_events(Translators&& translators)
  {
    publish_events(
      std::forward<Translators>(translators), 0, range_size(translators));
  }

  /// Publishes a subrange of translator objects using one claimed batch.
  template<std::ranges::input_range Translators>
  void publish_events(Translators&& translators,
                      size_type batch_starts_at,
                      size_type batch_size)
  {
    publish_batch(range_size(translators),
                  batch_starts_at,
                  batch_size,
                  [&](sequence_value_type hi) {
                    translate_translator_batch(
                      std::forward<Translators>(translators),
                      batch_starts_at,
                      batch_size,
                      hi);
                  });
  }

  /// Attempts to publish a range of translator objects using one claimed
  /// batch.
  template<std::ranges::input_range Translators>
  [[nodiscard]] auto try_publish_events(Translators&& translators) -> bool
  {
    return try_publish_events(
      std::forward<Translators>(translators), 0, range_size(translators));
  }

  /// Attempts to publish a subrange of translator objects using one claimed
  /// batch.
  template<std::ranges::input_range Translators>
  [[nodiscard]] auto try_publish_events(Translators&& translators,
                                        size_type batch_starts_at,
                                        size_type batch_size) -> bool
  {
    return try_publish_batch(range_size(translators),
                             batch_starts_at,
                             batch_size,
                             [&](sequence_value_type hi) {
                               translate_translator_batch(
                                 std::forward<Translators>(translators),
                                 batch_starts_at,
                                 batch_size,
                                 hi);
                             });
  }

  /// Publishes a batch of events by expanding tuple-like argument bundles into
  /// a shared translator.
  template<typename Translator, std::ranges::input_range ArgumentSets>
  void publish_events(Translator&& translator, ArgumentSets&& argument_sets)
  {
    publish_events(std::forward<Translator>(translator),
                   std::forward<ArgumentSets>(argument_sets),
                   0,
                   range_size(argument_sets));
  }

  /// Publishes a subrange of tuple-like argument bundles into a shared
  /// translator.
  template<typename Translator, std::ranges::input_range ArgumentSets>
  void publish_events(Translator&& translator,
                      ArgumentSets&& argument_sets,
                      size_type batch_starts_at,
                      size_type batch_size)
  {
    publish_batch(range_size(argument_sets),
                  batch_starts_at,
                  batch_size,
                  [&](sequence_value_type hi) {
                    translate_argument_batch(
                      std::forward<Translator>(translator),
                      std::forward<ArgumentSets>(argument_sets),
                      batch_starts_at,
                      batch_size,
                      hi);
                  });
  }

  /// Attempts to publish a batch of tuple-like argument bundles into a shared
  /// translator.
  template<typename Translator, std::ranges::input_range ArgumentSets>
  [[nodiscard]] auto try_publish_events(Translator&& translator,
                                        ArgumentSets&& argument_sets) -> bool
  {
    return try_publish_events(std::forward<Translator>(translator),
                              std::forward<ArgumentSets>(argument_sets),
                              0,
                              range_size(argument_sets));
  }

  /// Attempts to publish a subrange of tuple-like argument bundles into a
  /// shared translator.
  template<typename Translator, std::ranges::input_range ArgumentSets>
  [[nodiscard]] auto try_publish_events(Translator&& translator,
                                        ArgumentSets&& argument_sets,
                                        size_type batch_starts_at,
                                        size_type batch_size) -> bool
  {
    return try_publish_batch(range_size(argument_sets),
                             batch_starts_at,
                             batch_size,
                             [&](sequence_value_type hi) {
                               translate_argument_batch(
                                 std::forward<Translator>(translator),
                                 std::forward<ArgumentSets>(argument_sets),
                                 batch_starts_at,
                                 batch_size,
                                 hi);
                             });
  }

  /// Returns the underlying sequencer driving this ring buffer.
  [[nodiscard]] auto sequencer() noexcept -> sequencer_type&
  {
    return sequencer_;
  }

  /// Returns the underlying sequencer driving this ring buffer.
  [[nodiscard]] auto sequencer() const noexcept -> const sequencer_type&
  {
    return sequencer_;
  }

private:
  template<typename TargetSequencer, typename WaitStrategy>
  [[nodiscard]] static auto create_with_sequencer(event_factory factory,
                                                  size_type buffer_size,
                                                  WaitStrategy wait_strategy)
    -> ring_buffer<event_type, TargetSequencer, traits_type>
  {
    return ring_buffer<event_type, TargetSequencer, traits_type>{
      std::move(factory), buffer_size, std::move(wait_strategy)
    };
  }

  /// Validates the configured ring size and enforces power-of-two sizing.
  static auto validate_buffer_size(size_type buffer_size) -> size_type
  {
    if (buffer_size == 0) {
      throw std::invalid_argument{ "buffer_size must be greater than zero" };
    }

    if (!std::has_single_bit(buffer_size)) {
      throw std::invalid_argument{ "buffer_size must be a power of two" };
    }

    return buffer_size;
  }

  /// Fills the preallocated ring with freshly constructed event instances.
  void fill(event_factory factory)
  {
    for (auto& entry : entries_) {
      entry = factory();
    }
  }

  /// Maps a sequence to its physical slot within the ring.
  [[nodiscard]] auto index(sequence_value_type sequence) const noexcept
    -> size_type
  {
    return static_cast<size_type>(sequence) & index_mask_;
  }

  template<std::ranges::input_range Range>
  [[nodiscard]] static auto range_size(const Range& range) -> size_type
  {
    if constexpr (std::ranges::sized_range<Range>) {
      return static_cast<size_type>(std::ranges::size(range));
    } else {
      return static_cast<size_type>(std::ranges::distance(range));
    }
  }

  void validate_batch_arguments(size_type available_count,
                                size_type batch_starts_at,
                                size_type batch_size)
  {
    if (batch_starts_at > available_count) {
      throw std::invalid_argument{
        "batch_starts_at exceeds the available number of entries"
      };
    }

    if (batch_size > buffer_size()) {
      throw std::invalid_argument{
        "batch_size exceeds the capacity of the ring buffer"
      };
    }

    if (batch_starts_at + batch_size > available_count) {
      throw std::invalid_argument{
        "batch_starts_at + batch_size exceeds the available entries"
      };
    }
  }

  template<typename TranslateBatch>
  void publish_batch(size_type available_count,
                     size_type batch_starts_at,
                     size_type batch_size,
                     TranslateBatch&& translate_batch)
  {
    validate_batch_arguments(available_count, batch_starts_at, batch_size);

    if (batch_size == 0) {
      return;
    }

    std::invoke(std::forward<TranslateBatch>(translate_batch),
                next(batch_size));
  }

  template<typename TranslateBatch>
  [[nodiscard]] auto try_publish_batch(size_type available_count,
                                       size_type batch_starts_at,
                                       size_type batch_size,
                                       TranslateBatch&& translate_batch) -> bool
  {
    validate_batch_arguments(available_count, batch_starts_at, batch_size);

    if (batch_size == 0) {
      return true;
    }

    try {
      std::invoke(std::forward<TranslateBatch>(translate_batch),
                  try_next(batch_size));
      return true;
    } catch (const insufficient_capacity&) {
      return false;
    }
  }

  template<std::ranges::input_range Range, typename TranslateOne>
  void translate_batch_entries(const Range& range,
                               size_type batch_starts_at,
                               size_type batch_size,
                               sequence_value_type hi,
                               TranslateOne&& translate_one)
  {
    const auto lo = hi - static_cast<sequence_value_type>(batch_size) + 1;
    auto next_sequence = lo;
    auto index = size_type{};

    for (auto&& entry : range) {
      if (index >= batch_starts_at && index < batch_starts_at + batch_size) {
        std::invoke(std::forward<TranslateOne>(translate_one),
                    std::forward<decltype(entry)>(entry),
                    next_sequence++);
      }

      if (++index >= batch_starts_at + batch_size) {
        break;
      }
    }

    publish(lo, hi);
  }

  template<std::ranges::input_range Translators>
  void translate_translator_batch(Translators&& translators,
                                  size_type batch_starts_at,
                                  size_type batch_size,
                                  sequence_value_type hi)
  {
    translate_batch_entries(
      std::forward<Translators>(translators),
      batch_starts_at,
      batch_size,
      hi,
      [this](auto&& translator, sequence_value_type sequence) {
        disruptor::translate_event(
          std::forward<decltype(translator)>(translator),
          get(sequence),
          sequence);
      });
  }

  template<typename Translator, std::ranges::input_range ArgumentSets>
  void translate_argument_batch(Translator&& translator,
                                ArgumentSets&& argument_sets,
                                size_type batch_starts_at,
                                size_type batch_size,
                                sequence_value_type hi)
  {
    translate_batch_entries(
      std::forward<ArgumentSets>(argument_sets),
      batch_starts_at,
      batch_size,
      hi,
      [this, &translator](auto&& arguments, sequence_value_type sequence) {
        disruptor::translate_event_from_tuple(
          translator,
          get(sequence),
          sequence,
          std::forward<decltype(arguments)>(arguments));
      });
  }

  size_type index_mask_{};
  std::vector<event_type> entries_{};
  sequencer_type sequencer_;
};

template<typename Event,
         typename WaitStrategy = wait_strategies::blocking_wait_strategy,
         typename Traits = default_ring_buffer_traits<Event>>
/// Creates a ring buffer configured for the single-producer sequencing policy.
[[nodiscard]] inline auto
make_single_producer_ring_buffer(
  typename ring_buffer<Event, single_producer_sequencer<WaitStrategy>, Traits>::
    event_factory factory,
  typename Traits::size_type buffer_size,
  WaitStrategy wait_strategy = {})
  -> ring_buffer<Event, single_producer_sequencer<WaitStrategy>, Traits>
{
  return ring_buffer<Event, single_producer_sequencer<WaitStrategy>, Traits>::
    template create_single_producer<WaitStrategy>(
      std::move(factory), buffer_size, std::move(wait_strategy));
}

template<typename Event,
         typename WaitStrategy = wait_strategies::blocking_wait_strategy,
         typename Traits = default_ring_buffer_traits<Event>>
/// Creates a ring buffer configured for the multi-producer sequencing policy.
[[nodiscard]] inline auto
make_multi_producer_ring_buffer(
  typename ring_buffer<Event, multi_producer_sequencer<WaitStrategy>, Traits>::
    event_factory factory,
  typename Traits::size_type buffer_size,
  WaitStrategy wait_strategy = {})
  -> ring_buffer<Event, multi_producer_sequencer<WaitStrategy>, Traits>
{
  return ring_buffer<Event, multi_producer_sequencer<WaitStrategy>, Traits>::
    template create_multi_producer<WaitStrategy>(
      std::move(factory), buffer_size, std::move(wait_strategy));
}

} // namespace disruptor::core

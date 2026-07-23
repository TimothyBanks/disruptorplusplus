#pragma once

#include <concepts>
#include <cstddef>
#include <disruptor/core/insufficient_capacity.hpp>
#include <disruptor/core/ordering_policy.hpp>
#include <map>
#include <mutex>
#include <utility>

namespace disruptor::core {

/// Describes the outcome of submitting an event to an ingress sequencer.
enum class ingress_submit_status : uint8_t
{
  /// The event was accepted and one or more contiguous events were published.
  published = 0,
  /// The event was accepted but is waiting for an antecedent event.
  buffered = 1,
  /// The event was accepted but publication is currently blocked by ring
  /// capacity.
  capacity_limited = 2,
  /// Another pending event already has the same ordering key and sequence.
  duplicate = 3,
  /// The ordering sequence has already been published for this key.
  already_published = 4
};

struct ingress_submit_result
{
  ingress_submit_status status = ingress_submit_status::buffered;
  std::size_t published_count{};
  std::size_t pending_count{};

  /// Returns true when the submitted event was accepted by the sequencer.
  [[nodiscard]] explicit operator bool() const noexcept
  {
    return status != ingress_submit_status::duplicate &&
           status != ingress_submit_status::already_published;
  }
};

/// Buffers out-of-order ingress events and publishes only contiguous ordered
/// sequences into a ring buffer.
template<typename RingBuffer,
         typename OrderingPolicy,
         typename Event = RingBuffer::event_type>
  requires ingress_ordering_policy<OrderingPolicy, Event> &&
           std::assignable_from<typename RingBuffer::event_type&, Event&&>
class ingress_sequencer
{
public:
  using ring_buffer_type = RingBuffer;
  using ordering_policy_type = OrderingPolicy;
  using event_type = Event;
  using ring_event_type = ring_buffer_type::event_type;
  using key_type = ordering_policy_type::key_type;
  using ordering_sequence_type = ordering_policy_type::sequence_type;

  /// Creates an ingress sequencer that publishes accepted events into `ring`.
  explicit ingress_sequencer(ring_buffer_type& ring,
                             ordering_policy_type ordering_policy)
    : ring_{ &ring }
    , ordering_policy_{ std::move(ordering_policy) }
  {
  }

  ingress_sequencer(const ingress_sequencer&) = delete;
  auto operator=(const ingress_sequencer&) -> ingress_sequencer& = delete;

  ingress_sequencer(ingress_sequencer&&) = delete;
  auto operator=(ingress_sequencer&&) -> ingress_sequencer& = delete;

  ~ingress_sequencer() = default;

  /// Accepts an event, buffers it by ordering sequence, and publishes any
  /// newly contiguous events for the submitted ordering key.
  [[nodiscard]] auto submit(event_type event) -> ingress_submit_result
  {
    auto lock = std::scoped_lock{ mutex_ };

    const auto key = ordering_policy_.key(event);
    const auto ordering_sequence = ordering_policy_.sequence(event);
    auto& partition = partition_for(key);

    if (ordering_sequence < partition.next_expected) {
      return { ingress_submit_status::already_published,
               0,
               pending_count_locked() };
    }

    if (!partition.pending.emplace(ordering_sequence, std::move(event))
           .second) {
      return { ingress_submit_status::duplicate, 0, pending_count_locked() };
    }

    const auto published = drain_partition_locked(partition);
    return { status_after_submit(partition, published),
             published,
             pending_count_locked() };
  }

  /// Attempts to publish any currently contiguous buffered events across all
  /// ordering keys.
  [[nodiscard]] auto drain() -> std::size_t
  {
    auto lock = std::scoped_lock{ mutex_ };
    return drain_all_locked();
  }

  /// Attempts to publish any currently contiguous buffered events for one key.
  [[nodiscard]] auto drain(const key_type& key) -> std::size_t
  {
    auto lock = std::scoped_lock{ mutex_ };
    const auto match = partitions_.find(key);
    if (match == std::end(partitions_)) {
      return 0;
    }

    return drain_partition_locked(match->second);
  }

  /// Returns the next ordering sequence expected for a key.
  [[nodiscard]] auto next_expected(const key_type& key)
    -> ordering_sequence_type
  {
    auto lock = std::scoped_lock{ mutex_ };
    return partition_for(key).next_expected;
  }

  /// Overrides the next ordering sequence expected for a key.
  void set_next_expected(const key_type& key,
                         ordering_sequence_type next_expected)
  {
    auto lock = std::scoped_lock{ mutex_ };
    partition_for(key).next_expected = next_expected;
  }

  /// Returns the total number of buffered, unpublished events.
  [[nodiscard]] auto pending_count() const -> std::size_t
  {
    auto lock = std::scoped_lock{ mutex_ };
    return pending_count_locked();
  }

  /// Returns the number of buffered, unpublished events for one key.
  [[nodiscard]] auto pending_count(const key_type& key) const -> std::size_t
  {
    auto lock = std::scoped_lock{ mutex_ };
    const auto match = partitions_.find(key);
    return match == std::end(partitions_) ? 0 : match->second.pending.size();
  }

  /// Returns the number of ordering keys currently known to the sequencer.
  [[nodiscard]] auto partition_count() const -> std::size_t
  {
    auto lock = std::scoped_lock{ mutex_ };
    return partitions_.size();
  }

  /// Returns the wrapped ring buffer.
  [[nodiscard]] auto ring_buffer() noexcept -> ring_buffer_type&
  {
    return *ring_;
  }

  /// Returns the wrapped ring buffer.
  [[nodiscard]] auto ring_buffer() const noexcept -> const ring_buffer_type&
  {
    return *ring_;
  }

private:
  struct partition_state
  {
    explicit partition_state(ordering_sequence_type initial_sequence)
      : next_expected{ initial_sequence }
    {
    }

    ordering_sequence_type next_expected{};
    std::map<ordering_sequence_type, event_type> pending{};
  };

  [[nodiscard]] auto partition_for(const key_type& key) -> partition_state&
  {
    auto match = partitions_.find(key);
    if (match == std::end(partitions_)) {
      match =
        partitions_
          .emplace(key,
                   partition_state{ ordering_policy_.initial_sequence(key) })
          .first;
    }

    return match->second;
  }

  [[nodiscard]] auto pending_count_locked() const -> std::size_t
  {
    auto total = std::size_t{};
    for (const auto& [_, partition] : partitions_) {
      total += partition.pending.size();
    }
    return total;
  }

  [[nodiscard]] static auto status_after_submit(
    const partition_state& partition,
    std::size_t published) noexcept -> ingress_submit_status
  {
    if (published > 0) {
      return ingress_submit_status::published;
    }

    if (partition.pending.contains(partition.next_expected)) {
      return ingress_submit_status::capacity_limited;
    }

    return ingress_submit_status::buffered;
  }

  [[nodiscard]] auto drain_all_locked() -> std::size_t
  {
    auto total = std::size_t{};

    while (true) {
      auto selected = std::end(partitions_);
      auto selected_pending = std::size_t{};

      for (auto current = std::begin(partitions_);
           current != std::end(partitions_);
           ++current) {
        const auto& partition = current->second;
        if (!partition.pending.contains(partition.next_expected)) {
          continue;
        }

        if (selected == std::end(partitions_) ||
            partition.pending.size() > selected_pending) {
          selected = current;
          selected_pending = partition.pending.size();
        }
      }

      if (selected == std::end(partitions_)) {
        break;
      }

      const auto published = drain_partition_locked(selected->second);
      if (published == 0) {
        break;
      }

      total += published;
    }

    return total;
  }

  [[nodiscard]] auto drain_partition_locked(partition_state& partition)
    -> std::size_t
  {
    auto published = std::size_t{};

    while (true) {
      auto next = partition.pending.find(partition.next_expected);
      if (next == std::end(partition.pending)) {
        break;
      }

      typename ring_buffer_type::sequence_value_type ring_sequence{};
      try {
        ring_sequence = ring_->try_next();
      } catch (const insufficient_capacity&) {
        break;
      }

      ring_->get(ring_sequence) = std::move(next->second);
      ring_->publish(ring_sequence);
      partition.pending.erase(next);
      ++partition.next_expected;
      ++published;
    }

    return published;
  }

  ring_buffer_type* ring_{};
  ordering_policy_type ordering_policy_;
  mutable std::mutex mutex_;
  std::map<key_type, partition_state> partitions_;
};

} // namespace disruptor::core

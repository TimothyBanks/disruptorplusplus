#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>
#include <variant>

namespace disruptor::core {

namespace detail {

struct global_ordering_key
{
  template<typename Event>
  [[nodiscard]] auto operator()(const Event& /*event*/) const noexcept
    -> std::monostate
  {
    return {};
  }
};

} // namespace detail

/// Describes a policy that extracts an ordering key and sequence from an
/// event.
template<typename Policy, typename Event>
concept ingress_ordering_policy = requires(const Policy& policy,
                                           const Event& event,
                                           const Policy::key_type& key) {
  typename Policy::key_type;
  typename Policy::sequence_type;
  { policy.key(event) } -> std::convertible_to<typename Policy::key_type>;
  {
    policy.sequence(event)
  } -> std::convertible_to<typename Policy::sequence_type>;
  {
    policy.initial_sequence(key)
  } -> std::convertible_to<typename Policy::sequence_type>;
};

/// Treats events with the same extracted key as independently ordered streams.
template<typename Event, typename KeyExtractor, typename SequenceExtractor>
class keyed_ordering_policy
{
public:
  using event_type = Event;
  using key_type =
    std::decay_t<std::invoke_result_t<KeyExtractor, const event_type&>>;
  using sequence_type =
    std::decay_t<std::invoke_result_t<SequenceExtractor, const event_type&>>;

  keyed_ordering_policy(KeyExtractor key_extractor,
                        SequenceExtractor sequence_extractor,
                        sequence_type first_sequence = {})
    : key_extractor_{ std::move(key_extractor) }
    , sequence_extractor_{ std::move(sequence_extractor) }
    , first_sequence_{ first_sequence }
  {
  }

  [[nodiscard]] auto key(const event_type& event) const -> key_type
  {
    return std::invoke(key_extractor_, event);
  }

  [[nodiscard]] auto sequence(const event_type& event) const -> sequence_type
  {
    return std::invoke(sequence_extractor_, event);
  }

  [[nodiscard]] auto initial_sequence(const key_type& /*key*/) const noexcept
    -> sequence_type
  {
    return first_sequence_;
  }

private:
  KeyExtractor key_extractor_;
  SequenceExtractor sequence_extractor_;
  sequence_type first_sequence_{};
};

/// Treats all events as one globally ordered stream.
template<typename Event, typename SequenceExtractor>
using global_ordering_policy =
  keyed_ordering_policy<Event, detail::global_ordering_key, SequenceExtractor>;

/// Treats events with the same extracted key as independently ordered streams.
template<typename Event, typename KeyExtractor, typename SequenceExtractor>
using partitioned_ordering_policy =
  keyed_ordering_policy<Event, KeyExtractor, SequenceExtractor>;

template<typename Event, typename SequenceExtractor>
[[nodiscard]] auto
make_global_ordering_policy(
  SequenceExtractor&& sequence_extractor,
  std::decay_t<std::invoke_result_t<SequenceExtractor, const Event&>>
    first_sequence = {})
  -> global_ordering_policy<Event, std::decay_t<SequenceExtractor>>
{
  return global_ordering_policy<Event, std::decay_t<SequenceExtractor>>{
    detail::global_ordering_key{},
    std::forward<SequenceExtractor>(sequence_extractor),
    first_sequence
  };
}

template<typename Event, typename KeyExtractor, typename SequenceExtractor>
[[nodiscard]] auto
make_partitioned_ordering_policy(
  KeyExtractor&& key_extractor,
  SequenceExtractor&& sequence_extractor,
  std::decay_t<std::invoke_result_t<SequenceExtractor, const Event&>>
    first_sequence = {})
  -> partitioned_ordering_policy<Event,
                                 std::decay_t<KeyExtractor>,
                                 std::decay_t<SequenceExtractor>>
{
  return partitioned_ordering_policy<Event,
                                     std::decay_t<KeyExtractor>,
                                     std::decay_t<SequenceExtractor>>{
    std::forward<KeyExtractor>(key_extractor),
    std::forward<SequenceExtractor>(sequence_extractor),
    first_sequence
  };
}

} // namespace disruptor::core

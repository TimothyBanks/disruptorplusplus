#pragma once

#include <disruptor/core/sequence.hpp>
#include <span>
#include <vector>

namespace disruptor::core {

template<typename Sequence = sequence<>>
class fixed_sequence_group
{
public:
  using sequence_type = Sequence;
  using value_type = sequence_type::value_type;

  /// Creates an empty group that reports the sequence initial value.
  fixed_sequence_group() = default;

  /// Creates a group that exposes the minimum of the supplied sequences.
  explicit fixed_sequence_group(std::vector<const sequence_type*> sequences)
    : sequences_{ std::move(sequences) }
  {
  }

  /// Returns the minimum visible sequence across the grouped dependencies.
  [[nodiscard]] auto value() const noexcept -> value_type
  {
    return minimum_sequence_value(sequences_, sequence_type::initial_value);
  }

  /// Returns the grouped dependency list as a span.
  [[nodiscard]] auto sequences() const noexcept
    -> std::span<const sequence_type* const>
  {
    return { sequences_.data(), sequences_.size() };
  }

private:
  std::vector<const sequence_type*> sequences_;
};

} // namespace disruptor::core

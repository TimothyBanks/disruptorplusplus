#pragma once

#include "disruptor/core/sequence.hpp"

#include <algorithm>
#include <span>
#include <vector>

namespace disruptor::core {

template <typename Sequence = sequence<>>
class fixed_sequence_group
{
public:
    using sequence_type = Sequence;
    using value_type = typename sequence_type::value_type;

    /// Creates an empty group that reports the sequence initial value.
    fixed_sequence_group() = default;

    /// Creates a group that exposes the minimum of the supplied sequences.
    explicit fixed_sequence_group(std::vector<const sequence_type*> sequences)
        : sequences_(std::move(sequences))
    {
    }

    /// Returns the minimum visible sequence across the grouped dependencies.
    [[nodiscard]] auto value() const noexcept -> value_type
    {
        if (sequences_.empty()) {
            return sequence_type::initial_value;
        }

        auto minimum = sequences_.front()->value();
        for (const auto* sequence : sequences_) {
            if (sequence != nullptr) {
                minimum = std::min(minimum, sequence->value());
            }
        }

        return minimum;
    }

    /// Returns the grouped dependency list as a span.
    [[nodiscard]] auto sequences() const noexcept -> std::span<const sequence_type* const>
    {
        return { sequences_.data(), sequences_.size() };
    }

private:
    std::vector<const sequence_type*> sequences_ {};
};

} // namespace disruptor::core

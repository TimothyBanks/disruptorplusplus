#pragma once

#include "disruptor/core/sequence.hpp"

#include <algorithm>
#include <atomic>
#include <span>

namespace disruptor::core {

/// Returns the minimum available sequence across the cursor and any dependencies.
template <typename Sequence>
[[nodiscard]] inline auto minimum_available_sequence(
    const Sequence& cursor,
    std::span<const Sequence* const> dependencies) -> typename Sequence::value_type
{
    auto minimum = cursor.value();
    for (const auto* dependency : dependencies) {
        if (dependency != nullptr) {
            minimum = std::min(minimum, dependency->value());
        }
    }
    return minimum;
}

} // namespace disruptor::core

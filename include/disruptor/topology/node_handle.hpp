#pragma once

#include <cstddef>

namespace disruptor::topology {

using node_index = std::size_t;

/// Sentinel value used to represent an absent or uninitialized node reference.
inline constexpr node_index invalid_node_index = static_cast<node_index>(-1);

struct node_handle
{
    node_index value = invalid_node_index;

    /// Returns true when the handle refers to a node that was produced by a topology builder.
    [[nodiscard]] explicit operator bool() const noexcept
    {
        return value != invalid_node_index;
    }
};

} // namespace disruptor::topology

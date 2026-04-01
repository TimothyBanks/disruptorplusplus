#pragma once

#include <cstddef>

namespace disruptor::core {

template <typename Event>
struct default_ring_buffer_traits
{
    /// Event type stored in each ring slot.
    using event_type = Event;
    /// Size type used for buffer indexing and capacity calculations.
    using size_type = std::size_t;
};

} // namespace disruptor::core

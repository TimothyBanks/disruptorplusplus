#pragma once

#include "disruptor/core/sequence_traits.hpp"

namespace disruptor {

/// Matches handlers that want timeout callbacks while waiting for the next published sequence.
template <typename T, typename SequenceValue = core::default_sequence_traits::value_type>
concept timeout_handler =
    requires(T& value, SequenceValue sequence)
    {
        { value.on_timeout(sequence) } -> std::same_as<void>;
    };

} // namespace disruptor

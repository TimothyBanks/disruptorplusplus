#pragma once

namespace disruptor {

/// Matches handlers that want explicit start and shutdown notifications from a
/// processor.
template <typename T>
concept lifecycle_aware = requires(T& value) {
  { value.on_start() } -> std::same_as<void>;
  { value.on_shutdown() } -> std::same_as<void>;
};

}  // namespace disruptor

#pragma once

#include <cstdint>
#include <disruptor/rewind_action.hpp>
#include <exception>

namespace disruptor {

struct simple_batch_rewind_strategy
{
  /// Chooses whether a rewindable failure should retry the batch or be
  /// rethrown.
  [[nodiscard]] static auto handle_rewind_exception(
    const std::exception_ptr& exception,
    std::int32_t attempt) noexcept -> rewind_action;
};

} // namespace disruptor

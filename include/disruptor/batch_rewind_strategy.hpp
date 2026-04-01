#pragma once

#include "disruptor/rewind_action.hpp"

#include <exception>

namespace disruptor {

struct simple_batch_rewind_strategy {
  /// Chooses whether a rewindable failure should retry the batch or be
  /// rethrown.
  [[nodiscard]] auto handle_rewind_exception(std::exception_ptr /*exception*/,
                                             int /*attempt*/) const noexcept
      -> rewind_action {
    return rewind_action::rethrow_exception;
  }
};

}  // namespace disruptor

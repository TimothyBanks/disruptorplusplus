#pragma once

#include <disruptor/core/sequence_traits.hpp>
#include <exception>

namespace disruptor {

template<typename Event,
         typename SequenceValue = core::default_sequence_traits::value_type>
struct default_exception_handler
{
  /// Handles exceptions raised while processing a specific event.
  void handle_event_exception(const std::exception_ptr& /*exception*/,
                              SequenceValue /*sequence*/,
                              Event* /*event*/) const noexcept
  {
  }

  /// Handles exceptions raised from a processor's startup hook.
  void handle_on_start_exception(
    const std::exception_ptr& /*exception*/) const noexcept
  {
  }

  /// Handles exceptions raised from a processor's shutdown hook.
  void handle_on_shutdown_exception(
    const std::exception_ptr& /*exception*/) const noexcept
  {
  }

  /// Handles exceptions raised while running a timeout callback.
  void handle_on_timeout_exception(const std::exception_ptr& /*exception*/,
                                   SequenceValue /*sequence*/) const noexcept
  {
  }
};

} // namespace disruptor

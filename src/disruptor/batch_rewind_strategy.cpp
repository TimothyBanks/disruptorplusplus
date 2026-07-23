#include <disruptor/batch_rewind_strategy.hpp>

namespace disruptor {

auto
simple_batch_rewind_strategy::handle_rewind_exception(
  const std::exception_ptr& /*exception*/,
  std::int32_t /*attempt*/) noexcept -> rewind_action
{
  return rewind_action::rethrow_exception;
}

} // namespace disruptor

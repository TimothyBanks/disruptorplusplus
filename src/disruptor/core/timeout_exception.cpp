#include <disruptor/core/timeout_exception.hpp>

namespace disruptor::core {

timeout_exception::timeout_exception()
  : std::runtime_error{ "sequence barrier wait timed out" }
{
}

} // namespace disruptor::core

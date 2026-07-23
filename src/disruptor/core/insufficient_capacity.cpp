#include <disruptor/core/insufficient_capacity.hpp>

namespace disruptor::core {

insufficient_capacity::insufficient_capacity()
  : std::runtime_error{ "insufficient capacity available in the ring buffer" }
{
}

} // namespace disruptor::core

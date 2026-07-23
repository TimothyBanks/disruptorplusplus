#include <disruptor/topology/node_handle.hpp>

namespace disruptor::topology {

node_handle::
operator bool() const noexcept
{
  return value != invalid_node_index;
}

} // namespace disruptor::topology

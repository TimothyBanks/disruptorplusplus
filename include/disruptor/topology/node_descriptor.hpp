#pragma once

#include "disruptor/runtime/thread_policy.hpp"
#include "disruptor/topology/node_handle.hpp"

#include <string>

namespace disruptor::topology {

/// Base descriptor shared by all topology nodes.
struct node_descriptor
{
    /// Stable node handle assigned by the topology blueprint.
    node_handle handle {};
    /// Human-readable node name.
    std::string name {};
    /// Thread placement hints associated with the node.
    runtime::thread_policy thread {};
};

} // namespace disruptor::topology

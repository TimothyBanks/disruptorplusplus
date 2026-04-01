#pragma once

#include "disruptor/topology/node_handle.hpp"

namespace disruptor::topology {

/// Represents an ordering edge between two topology nodes.
struct dependency_edge
{
    /// Node that must finish processing before the downstream node can continue.
    node_handle upstream {};
    /// Node that depends on the upstream node for visibility/ordering.
    node_handle downstream {};
};

} // namespace disruptor::topology

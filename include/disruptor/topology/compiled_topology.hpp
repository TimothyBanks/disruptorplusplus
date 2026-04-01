#pragma once

#include "disruptor/core/producer_mode.hpp"
#include "disruptor/topology/consumer_descriptor.hpp"
#include "disruptor/topology/dependency_edge.hpp"
#include "disruptor/topology/producer_descriptor.hpp"

#include <cstddef>
#include <vector>

namespace disruptor::topology {

/// Immutable snapshot of a topology description that a runtime builder can validate and materialize.
struct compiled_topology
{
    /// Ring size shared by all nodes in this compiled topology.
    std::size_t ring_size = 0;
    /// Producer coordination mode for the shared ring.
    core::producer_mode producer_mode = core::producer_mode::single;
    /// Producer nodes participating in the topology.
    std::vector<producer_descriptor> producers {};
    /// Consumer nodes participating in the topology.
    std::vector<consumer_descriptor> consumers {};
    /// Dependency edges describing consumer ordering.
    std::vector<dependency_edge> dependencies {};
};

} // namespace disruptor::topology

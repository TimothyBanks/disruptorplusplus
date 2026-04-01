#pragma once

#include "disruptor/topology/node_handle.hpp"

#include <string>

namespace disruptor::topology {

/// Describes a producer node as it appears in a topology snapshot.
struct producer_descriptor
{
    /// Stable node handle used when wiring dependencies or diagnostics.
    node_handle handle {};
    /// Human-readable producer name.
    std::string name {};
};

} // namespace disruptor::topology

#pragma once

#include "disruptor/runtime/thread_policy.hpp"
#include "disruptor/topology/node_handle.hpp"

#include <string>

namespace disruptor::topology {

/// Describes a consumer node as it appears in a topology snapshot.
struct consumer_descriptor
{
    /// Stable node handle used when expressing dependencies.
    node_handle handle {};
    /// Human-readable node name.
    std::string name {};
    /// Optional descriptive handler type name for diagnostics and topology inspection.
    std::string handler_type_name {};
    /// Optional descriptive processor-factory type name for custom processor wiring.
    std::string processor_factory_type_name {};
    /// Optional descriptive exception-handler type name associated with this consumer.
    std::string exception_handler_type_name {};
    /// Optional descriptive rewind-strategy type name associated with this consumer.
    std::string rewind_strategy_type_name {};
    /// Thread placement hints that should be applied when this consumer is launched.
    runtime::thread_policy thread {};
};

} // namespace disruptor::topology

#pragma once

#include "disruptor/runtime/thread_policy.hpp"
#include "disruptor/topology/consumer_descriptor.hpp"
#include "disruptor/topology/dependency_edge.hpp"
#include "disruptor/topology/node_descriptor.hpp"
#include "disruptor/topology/node_handle.hpp"
#include "disruptor/topology/producer_descriptor.hpp"

#include <string>
#include <vector>

namespace disruptor::topology {

class topology_blueprint {
 public:
  /// Creates an empty topology blueprint that can be incrementally wired before
  /// runtime construction.
  topology_blueprint() = default;

  /// Registers a producer node that can publish into the topology's shared
  /// event stream.
  [[nodiscard]] auto add_producer(std::string name = "producer") -> node_handle;

  /// Registers a consumer node together with descriptive metadata used by the
  /// DSL and runtime facade.
  [[nodiscard]] auto add_consumer(std::string name,
                                  std::string handler_type_name = {},
                                  runtime::thread_policy thread = {})
      -> node_handle;

  /// Adds a stage node using consumer semantics when only a stage name and
  /// thread policy are relevant.
  [[nodiscard]] auto add_stage(std::string name,
                               runtime::thread_policy thread = {})
      -> node_handle;

  /// Declares that the downstream node may only observe an event after the
  /// upstream node has processed it.
  void add_dependency(node_handle upstream, node_handle downstream);

  /// Associates an exception-handler type name with a consumer node for later
  /// runtime materialization.
  void set_exception_handler(node_handle handle,
                             std::string exception_handler_type_name);

  /// Associates a rewind-strategy type name with a consumer node for later
  /// runtime materialization.
  void set_rewind_strategy(node_handle handle,
                           std::string rewind_strategy_type_name);

  /// Associates a processor-factory type name with a consumer node for later
  /// runtime materialization.
  void set_processor_factory(node_handle handle,
                             std::string processor_factory_type_name);

  /// Returns true when no producers or consumers have been registered yet.
  [[nodiscard]] auto empty() const noexcept -> bool;
  /// Returns the consumer stages tracked by the blueprint.
  [[nodiscard]] auto stages() const noexcept
      -> const std::vector<consumer_descriptor>&;
  /// Returns the producer nodes tracked by the blueprint.
  [[nodiscard]] auto producers() const noexcept
      -> const std::vector<producer_descriptor>&;
  /// Returns the consumer nodes tracked by the blueprint.
  [[nodiscard]] auto consumers() const noexcept
      -> const std::vector<consumer_descriptor>&;
  /// Returns the dependency edges that define ordering between nodes.
  [[nodiscard]] auto dependencies() const noexcept
      -> const std::vector<dependency_edge>&;

 private:
  std::vector<node_descriptor> nodes_{};
  std::vector<producer_descriptor> producers_{};
  std::vector<consumer_descriptor> consumers_{};
  std::vector<dependency_edge> dependencies_{};
};

}  // namespace disruptor::topology

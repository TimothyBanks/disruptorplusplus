#pragma once

#include <cstddef>
#include <disruptor/core/producer_mode.hpp>
#include <disruptor/runtime/thread_policy.hpp>
#include <disruptor/topology/compiled_topology.hpp>
#include <disruptor/topology/topology_blueprint.hpp>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace disruptor::topology {

template<typename Event>
class topology
{
public:
  using event_type = Event;

  /// Creates a typed topology description for one shared event stream and a
  /// chosen producer mode.
  explicit topology(
    std::size_t ring_size,
    core::producer_mode producer_mode = core::producer_mode::single) noexcept
    : ring_size_{ ring_size }
    , producer_mode_{ producer_mode }
  {
  }

  /// Adds a named consumer stage and returns the handle used to express
  /// downstream dependencies.
  [[nodiscard]] auto handle_with(std::string name,
                                 runtime::thread_policy thread = {})
    -> node_handle
  {
    return blueprint_.add_consumer(std::move(name), {}, std::move(thread));
  }

  /// Adds a producer node to the topology description.
  [[nodiscard]] auto add_producer(std::string name = "producer") -> node_handle
  {
    return blueprint_.add_producer(std::move(name));
  }

  /// Adds a consumer node with optional handler metadata and thread placement
  /// hints.
  [[nodiscard]] auto add_consumer(std::string name,
                                  std::string handler_type_name = {},
                                  runtime::thread_policy thread = {})
    -> node_handle
  {
    return blueprint_.add_consumer(
      std::move(name), std::move(handler_type_name), std::move(thread));
  }

  /// Adds a dependency edge from one upstream node to one downstream node.
  auto after(node_handle upstream, node_handle downstream) -> topology&
  {
    blueprint_.add_dependency(upstream, downstream);
    return *this;
  }

  /// Adds the same downstream dependency for each upstream node in the
  /// provided set.
  auto after(std::initializer_list<node_handle> upstreams,
             node_handle downstream) -> topology&
  {
    for (const auto upstream : upstreams) {
      blueprint_.add_dependency(upstream, downstream);
    }
    return *this;
  }

  /// Associates an exception-handler type name with a previously registered
  /// consumer node.
  void set_exception_handler(node_handle handle,
                             std::string exception_handler_type_name)
  {
    set_consumer_metadata(handle,
                          std::move(exception_handler_type_name),
                          &topology_blueprint::set_exception_handler);
  }

  /// Associates a rewind-strategy type name with a previously registered
  /// consumer node.
  void set_rewind_strategy(node_handle handle,
                           std::string rewind_strategy_type_name)
  {
    set_consumer_metadata(handle,
                          std::move(rewind_strategy_type_name),
                          &topology_blueprint::set_rewind_strategy);
  }

  /// Associates a processor-factory type name with a previously registered
  /// consumer node.
  void set_processor_factory(node_handle handle,
                             std::string processor_factory_type_name)
  {
    set_consumer_metadata(handle,
                          std::move(processor_factory_type_name),
                          &topology_blueprint::set_processor_factory);
  }

  /// Returns the configured ring size for the event stream represented by this
  /// topology.
  [[nodiscard]] auto ring_size() const noexcept -> std::size_t
  {
    return ring_size_;
  }

  /// Returns whether the topology is intended for single- or multi-producer
  /// publication.
  [[nodiscard]] auto producer_mode() const noexcept -> core::producer_mode
  {
    return producer_mode_;
  }

  /// Returns the blueprint backing this topology description.
  [[nodiscard]] auto blueprint() const noexcept -> const topology_blueprint&
  {
    return blueprint_;
  }

  /// Returns the producer descriptors currently registered in the topology.
  [[nodiscard]] auto producers() const noexcept
    -> const std::vector<producer_descriptor>&
  {
    return blueprint_.producers();
  }

  /// Returns the consumer descriptors currently registered in the topology.
  [[nodiscard]] auto consumers() const noexcept
    -> const std::vector<consumer_descriptor>&
  {
    return blueprint_.consumers();
  }

  /// Produces a value snapshot of the current topology that runtime builders
  /// can validate and materialize.
  [[nodiscard]] auto build() const -> compiled_topology
  {
    return compiled_topology{ .ring_size = ring_size_,
                              .producer_mode = producer_mode_,
                              .producers = blueprint_.producers(),
                              .consumers = blueprint_.consumers(),
                              .dependencies = blueprint_.dependencies() };
  }

private:
  using metadata_setter = void (topology_blueprint::*)(node_handle,
                                                       std::string);

  void set_consumer_metadata(node_handle handle,
                             std::string metadata,
                             metadata_setter setter)
  {
    (blueprint_.*setter)(handle, std::move(metadata));
  }

  std::size_t ring_size_{};
  core::producer_mode producer_mode_ = core::producer_mode::single;
  topology_blueprint blueprint_;
};

} // namespace disruptor::topology

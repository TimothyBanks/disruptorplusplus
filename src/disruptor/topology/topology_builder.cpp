#include <disruptor/topology/topology_builder.hpp>

#include <algorithm>
#include <stdexcept>

namespace disruptor::topology {

namespace {

void
validate_handle(node_handle handle, std::size_t stage_count, const char* role)
{
  if (!handle) {
    throw std::invalid_argument{ std::string{ role } + " handle is invalid" };
  }

  if (handle.value >= stage_count) {
    throw std::out_of_range{ std::string{ role } + " handle is out of range" };
  }
}

auto
find_consumer(std::vector<consumer_descriptor>& consumers,
              node_handle handle,
              const char* role) -> consumer_descriptor&
{
  const auto match = std::ranges::find_if(
    consumers, [handle](const consumer_descriptor& consumer) {
      return consumer.handle.value == handle.value;
    });

  if (match == std::end(consumers)) {
    throw std::invalid_argument{ std::string{ role } +
                                 " handle does not refer to a consumer node" };
  }

  return *match;
}

void
set_consumer_metadata(std::vector<consumer_descriptor>& consumers,
                      node_handle handle,
                      std::size_t stage_count,
                      std::string consumer_descriptor::* field,
                      std::string value)
{
  validate_handle(handle, stage_count, "consumer");
  find_consumer(consumers, handle, "consumer").*field = std::move(value);
}

} // namespace

topology_blueprint::topology_blueprint() = default;

auto
topology_blueprint::add_stage(std::string name, runtime::thread_policy thread)
  -> node_handle
{
  return add_consumer(std::move(name), {}, std::move(thread));
}

auto
topology_blueprint::add_producer(std::string name) -> node_handle
{
  const auto handle = node_handle{ nodes_.size() };
  nodes_.push_back(
    node_descriptor{ .handle = handle, .name = name, .thread = {} });
  producers_.push_back(
    producer_descriptor{ .handle = handle, .name = std::move(name) });
  return handle;
}

auto
topology_blueprint::add_consumer(std::string name,
                                 std::string handler_type_name,
                                 runtime::thread_policy thread) -> node_handle
{
  const auto handle = node_handle{ nodes_.size() };
  nodes_.push_back(
    node_descriptor{ .handle = handle, .name = name, .thread = thread });
  consumers_.push_back(
    consumer_descriptor{ .handle = handle,
                         .name = std::move(name),
                         .handler_type_name = std::move(handler_type_name),
                         .processor_factory_type_name = {},
                         .exception_handler_type_name = {},
                         .rewind_strategy_type_name = {},
                         .thread = std::move(thread) });
  return handle;
}

void
topology_blueprint::add_dependency(node_handle upstream, node_handle downstream)
{
  validate_handle(upstream, nodes_.size(), "upstream");
  validate_handle(downstream, nodes_.size(), "downstream");
  dependencies_.push_back(
    dependency_edge{ .upstream = upstream, .downstream = downstream });
}

void
topology_blueprint::set_exception_handler(
  node_handle handle,
  std::string exception_handler_type_name)
{
  set_consumer_metadata(consumers_,
                        handle,
                        nodes_.size(),
                        &consumer_descriptor::exception_handler_type_name,
                        std::move(exception_handler_type_name));
}

void
topology_blueprint::set_rewind_strategy(node_handle handle,
                                        std::string rewind_strategy_type_name)
{
  set_consumer_metadata(consumers_,
                        handle,
                        nodes_.size(),
                        &consumer_descriptor::rewind_strategy_type_name,
                        std::move(rewind_strategy_type_name));
}

void
topology_blueprint::set_processor_factory(
  node_handle handle,
  std::string processor_factory_type_name)
{
  set_consumer_metadata(consumers_,
                        handle,
                        nodes_.size(),
                        &consumer_descriptor::processor_factory_type_name,
                        std::move(processor_factory_type_name));
}

auto
topology_blueprint::empty() const noexcept -> bool
{
  return nodes_.empty();
}

auto
topology_blueprint::stages() const noexcept
  -> const std::vector<consumer_descriptor>&
{
  return consumers_;
}

auto
topology_blueprint::producers() const noexcept
  -> const std::vector<producer_descriptor>&
{
  return producers_;
}

auto
topology_blueprint::consumers() const noexcept
  -> const std::vector<consumer_descriptor>&
{
  return consumers_;
}

auto
topology_blueprint::dependencies() const noexcept
  -> const std::vector<dependency_edge>&
{
  return dependencies_;
}

} // namespace disruptor::topology

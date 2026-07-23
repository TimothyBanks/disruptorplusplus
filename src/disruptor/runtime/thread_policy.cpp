#include <disruptor/runtime/thread_policy.hpp>

namespace disruptor::runtime {

namespace {

template<typename Optional>
auto
is_requested(const Optional& value) noexcept -> bool
{
  return value.has_value();
}

} // namespace

auto
thread_policy::requests_affinity() const noexcept -> bool
{
  return is_requested(cpu_affinity);
}

auto
thread_policy::requests_numa() const noexcept -> bool
{
  return is_requested(numa_node);
}

auto
thread_policy::requests_priority() const noexcept -> bool
{
  return is_requested(scheduling_priority);
}

} // namespace disruptor::runtime

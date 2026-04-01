#include "disruptor/runtime/thread_policy.hpp"

namespace disruptor::runtime {

auto thread_policy::requests_affinity() const noexcept -> bool
{
    return cpu_affinity.has_value();
}

auto thread_policy::requests_numa() const noexcept -> bool
{
    return numa_node.has_value();
}

auto thread_policy::requests_priority() const noexcept -> bool
{
    return scheduling_priority.has_value();
}

} // namespace disruptor::runtime

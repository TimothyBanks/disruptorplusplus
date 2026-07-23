#include <disruptor/runtime/affinity.hpp>

namespace disruptor::runtime {

auto
on_cpu(uint32_t cpu) -> thread_policy
{
  return { .cpu_affinity = cpu,
           .numa_node = {},
           .scheduling_priority = {},
           .name = {},
           .best_effort = true };
}

} // namespace disruptor::runtime

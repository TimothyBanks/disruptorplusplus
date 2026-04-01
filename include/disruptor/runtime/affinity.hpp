#pragma once

#include "disruptor/runtime/thread_policy.hpp"

namespace disruptor::runtime {

/// Creates a thread policy that prefers running the target thread on a specific CPU.
[[nodiscard]] inline auto on_cpu(unsigned cpu) -> thread_policy
{
    thread_policy policy;
    policy.cpu_affinity = cpu;
    return policy;
}

} // namespace disruptor::runtime

#pragma once

#include <disruptor/runtime/thread_policy.hpp>

namespace disruptor::runtime {

/// Creates a thread policy that prefers running the target thread on a
/// specific CPU.
[[nodiscard]] auto
on_cpu(uint32_t cpu) -> thread_policy;

} // namespace disruptor::runtime

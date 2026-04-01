#pragma once

#include <optional>
#include <string>

namespace disruptor::runtime {

struct thread_policy
{
    std::optional<unsigned> cpu_affinity {};
    std::optional<unsigned> numa_node {};
    std::optional<int> scheduling_priority {};
    std::string name {};
    bool best_effort = true;

    /// Returns true when a CPU affinity target has been requested.
    [[nodiscard]] auto requests_affinity() const noexcept -> bool;
    /// Returns true when a NUMA node preference has been requested.
    [[nodiscard]] auto requests_numa() const noexcept -> bool;
    /// Returns true when an OS scheduling priority has been requested.
    [[nodiscard]] auto requests_priority() const noexcept -> bool;
};

} // namespace disruptor::runtime

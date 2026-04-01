#pragma once

#include "disruptor/runtime/thread_policy.hpp"

#include <functional>
#include <stop_token>
#include <string>

namespace disruptor::runtime {

/// Stores the runtime hooks needed to start and stop a consumer thread along with its placement hints.
struct consumer_launcher
{
    /// Human-readable name used for diagnostics and thread naming.
    std::string name {};
    /// Thread placement and scheduling preferences for the launched consumer.
    thread_policy thread {};
    /// Starts the consumer loop and keeps it running until the supplied stop token is requested.
    std::function<void(std::stop_token)> run {};
    /// Requests an immediate halt for the consumer loop.
    std::function<void()> halt {};
};

} // namespace disruptor::runtime

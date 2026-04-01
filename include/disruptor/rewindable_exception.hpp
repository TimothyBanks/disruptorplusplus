#pragma once

#include <stdexcept>
#include <string>

namespace disruptor {

class rewindable_exception : public std::runtime_error
{
public:
    /// Captures a handler failure that a rewind strategy may choose to retry.
    explicit rewindable_exception(std::string message)
        : std::runtime_error(std::move(message))
    {
    }
};

} // namespace disruptor

#pragma once

#include <stdexcept>

namespace disruptor::core {

class timeout_exception : public std::runtime_error
{
public:
    /// Reports that a wait strategy timed out before the requested sequence became available.
    timeout_exception()
        : std::runtime_error("sequence barrier wait timed out")
    {
    }
};

} // namespace disruptor::core

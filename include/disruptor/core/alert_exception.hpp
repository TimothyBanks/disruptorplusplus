#pragma once

#include <stdexcept>

namespace disruptor::core {

class alert_exception : public std::runtime_error
{
public:
    /// Reports that a barrier wait was interrupted by an explicit alert.
    alert_exception()
        : std::runtime_error("sequence barrier alerted")
    {
    }
};

} // namespace disruptor::core

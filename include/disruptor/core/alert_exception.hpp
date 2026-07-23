#pragma once

#include <stdexcept>

namespace disruptor::core {

/// Reports that a barrier wait was interrupted by an explicit alert.
class alert_exception : public std::runtime_error
{
public:
  alert_exception();
};

} // namespace disruptor::core

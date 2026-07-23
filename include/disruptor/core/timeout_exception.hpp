#pragma once

#include <stdexcept>

namespace disruptor::core {

/// Reports that a wait strategy timed out before the requested sequence
/// became available.
class timeout_exception : public std::runtime_error
{
public:
  timeout_exception();
};

} // namespace disruptor::core

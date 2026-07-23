#pragma once

#include <stdexcept>

namespace disruptor::core {

/// Reports that a non-blocking claim could not reserve enough contiguous
/// ring capacity.
class insufficient_capacity : public std::runtime_error
{
public:
  insufficient_capacity();
};

} // namespace disruptor::core

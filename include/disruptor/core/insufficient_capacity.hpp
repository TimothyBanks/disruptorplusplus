#pragma once

#include <stdexcept>

namespace disruptor::core {

class insufficient_capacity : public std::runtime_error {
 public:
  /// Reports that a non-blocking claim could not reserve enough contiguous ring
  /// capacity.
  insufficient_capacity()
      : std::runtime_error(
            "insufficient capacity available in the ring buffer") {}
};

}  // namespace disruptor::core

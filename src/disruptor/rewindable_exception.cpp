#include <disruptor/rewindable_exception.hpp>

#include <utility>

namespace disruptor {

rewindable_exception::rewindable_exception(const std::string& message)
  : std::runtime_error{ message }
{
}

} // namespace disruptor

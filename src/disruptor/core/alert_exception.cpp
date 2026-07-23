#include <disruptor/core/alert_exception.hpp>

namespace disruptor::core {

alert_exception::alert_exception()
  : std::runtime_error{ "sequence barrier alerted" }
{
}

} // namespace disruptor::core

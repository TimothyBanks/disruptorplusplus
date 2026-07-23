#pragma once

#include <disruptor/batch_event_processor.hpp>
#include <type_traits>
#include <utility>

namespace disruptor {

template<typename ExceptionHandler = void,
         typename Traits = core::default_processor_traits<>>
class batch_event_processor_builder
{
public:
  /// Builds a batch event processor with the configured traits and exception
  /// handler policy.
  template<typename DataProvider, typename Barrier, typename Handler>
  [[nodiscard]] auto build(DataProvider& data_provider,
                           Barrier& barrier,
                           Handler&& handler) const
  {
    if constexpr (std::is_void_v<ExceptionHandler>) {
      using exception_handler_type =
        default_exception_handler<typename DataProvider::event_type>;
      return batch_event_processor<DataProvider,
                                   Barrier,
                                   std::decay_t<Handler>,
                                   exception_handler_type,
                                   Traits>(
        data_provider, barrier, std::forward<Handler>(handler));
    } else {
      return batch_event_processor<DataProvider,
                                   Barrier,
                                   std::decay_t<Handler>,
                                   ExceptionHandler,
                                   Traits>(
        data_provider, barrier, std::forward<Handler>(handler));
    }
  }
};

} // namespace disruptor

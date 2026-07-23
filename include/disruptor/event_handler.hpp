#pragma once

#include <concepts>
#include <disruptor/core/sequence_traits.hpp>
#include <functional>
#include <type_traits>
#include <utility>

namespace disruptor {

/// Describes a handler callable that consumes an event, its sequence, and
/// end-of-batch state.
template<typename Handler,
         typename Event,
         typename SequenceValue = core::default_sequence_traits::value_type>
concept event_handler =
  requires(Handler& handler,
           Event& event,
           SequenceValue sequence,
           bool end_of_batch) {
    { std::invoke(handler, event, sequence, end_of_batch) };
  } ||
  requires(Handler& handler,
           Event& event,
           SequenceValue sequence,
           bool end_of_batch) {
    { handler.on_event(event, sequence, end_of_batch) };
  };

/// Invokes an event handler through either a free-callable or `on_event`
/// member shape.
template<typename Handler, typename Event, typename SequenceValue>
inline void
invoke_event_handler(Handler& handler,
                     Event& event,
                     SequenceValue sequence,
                     bool end_of_batch)
{
  if constexpr (requires {
                  std::invoke(handler, event, sequence, end_of_batch);
                }) {
    std::invoke(handler, event, sequence, end_of_batch);
  } else {
    handler.on_event(event, sequence, end_of_batch);
  }
}

/// Invokes an optional handler hook when the supplied callback is well-formed.
template<typename Handler, typename Callback>
inline void
notify_if_supported(Handler& handler, Callback&& callback)
{
  if constexpr (requires { std::forward<Callback>(callback)(handler); }) {
    std::forward<Callback>(callback)(handler);
  }
}

/// Calls the handler's optional batch-start hook when present.
template<typename Handler>
inline void
notify_on_batch_start(Handler& handler,
                      std::size_t batch_size,
                      std::size_t available)
{
  notify_if_supported(handler, [=](auto& target) {
    target.on_batch_start(batch_size, available);
  });
}

/// Calls the handler's optional startup hook when present.
template<typename Handler>
inline void
notify_on_start(Handler& handler)
{
  notify_if_supported(handler, [](auto& target) { target.on_start(); });
}

/// Calls the handler's optional shutdown hook when present.
template<typename Handler>
inline void
notify_on_shutdown(Handler& handler)
{
  notify_if_supported(handler, [](auto& target) { target.on_shutdown(); });
}

/// Calls the handler's optional timeout hook when present.
template<typename Handler, typename SequenceValue>
inline void
notify_on_timeout(Handler& handler, SequenceValue sequence)
{
  notify_if_supported(handler,
                      [=](auto& target) { target.on_timeout(sequence); });
}

} // namespace disruptor

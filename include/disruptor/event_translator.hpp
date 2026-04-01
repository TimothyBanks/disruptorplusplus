#pragma once

#include "disruptor/core/sequence_traits.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace disruptor {

template <typename Translator,
          typename Event,
          typename SequenceValue,
          typename... Args>
inline void translate_event(Translator&& translator,
                            Event& event,
                            SequenceValue sequence,
                            Args&&... args);

namespace detail {

template <typename Translator,
          typename Event,
          typename SequenceValue,
          typename Tuple,
          std::size_t... Index>
inline void translate_event_from_tuple_impl(Translator&& translator,
                                            Event& event,
                                            SequenceValue sequence,
                                            Tuple&& arguments,
                                            std::index_sequence<Index...>) {
  translate_event(std::forward<Translator>(translator), event, sequence,
                  std::get<Index>(std::forward<Tuple>(arguments))...);
}

}  // namespace detail

/// Describes a translator callable that writes user data into a preallocated
/// event instance.
template <typename Translator,
          typename Event,
          typename SequenceValue = core::default_sequence_traits::value_type,
          typename... Args>
concept event_translator =
    requires(Translator& translator,
             Event& event,
             SequenceValue sequence,
             Args&&... args) {
      { std::invoke(translator, event, sequence, std::forward<Args>(args)...) };
    } ||
    requires(Translator& translator,
             Event& event,
             SequenceValue sequence,
             Args&&... args) {
      { translator.translate_to(event, sequence, std::forward<Args>(args)...) };
    };

/// Invokes a translator through either a free-callable or `translate_to` member
/// shape.
template <typename Translator,
          typename Event,
          typename SequenceValue,
          typename... Args>
inline void translate_event(Translator&& translator,
                            Event& event,
                            SequenceValue sequence,
                            Args&&... args) {
  if constexpr (requires {
                  std::invoke(std::forward<Translator>(translator), event,
                              sequence, std::forward<Args>(args)...);
                }) {
    std::invoke(std::forward<Translator>(translator), event, sequence,
                std::forward<Args>(args)...);
  } else {
    std::forward<Translator>(translator)
        .translate_to(event, sequence, std::forward<Args>(args)...);
  }
}

/// Describes a tuple-like argument bundle that can be expanded into a
/// translator invocation.
template <typename Translator,
          typename Event,
          typename SequenceValue,
          typename Tuple>
concept tuple_event_translator = requires(Translator&& translator,
                                          Event& event,
                                          SequenceValue sequence,
                                          Tuple&& arguments) {
  detail::translate_event_from_tuple_impl(
      std::forward<Translator>(translator), event, sequence,
      std::forward<Tuple>(arguments),
      std::make_index_sequence<
          std::tuple_size_v<std::remove_reference_t<Tuple>>>{});
};

/// Invokes a translator using a tuple-like bundle of arguments.
template <typename Translator,
          typename Event,
          typename SequenceValue,
          typename Tuple>
  requires tuple_event_translator<Translator, Event, SequenceValue, Tuple>
inline void translate_event_from_tuple(Translator&& translator,
                                       Event& event,
                                       SequenceValue sequence,
                                       Tuple&& arguments) {
  detail::translate_event_from_tuple_impl(
      std::forward<Translator>(translator), event, sequence,
      std::forward<Tuple>(arguments),
      std::make_index_sequence<
          std::tuple_size_v<std::remove_reference_t<Tuple>>>{});
}

}  // namespace disruptor

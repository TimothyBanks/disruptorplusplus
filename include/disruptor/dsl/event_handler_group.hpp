#pragma once

#include <disruptor/dsl/type_name.hpp>
#include <disruptor/runtime/thread_policy.hpp>
#include <disruptor/topology/topology_builder.hpp>
#include <string>
#include <utility>
#include <vector>

namespace disruptor::dsl {

template<typename Event>
class event_handler_group
{
public:
  using topology_type = topology::topology<Event>;
  using handle_type = topology::node_handle;

  /// Creates a dependency group over the supplied topology node handles.
  event_handler_group(topology_type& topology, std::vector<handle_type> handles)
    : topology_{ &topology }
    , handles_{ std::move(handles) }
  {
  }

  /// Adds a downstream consumer with an inferred type-based display name.
  template<typename Handler>
  [[nodiscard]] auto then(Handler&& handler, runtime::thread_policy thread = {})
    -> event_handler_group
  {
    return then(detail::default_type_name<Handler>(),
                std::forward<Handler>(handler),
                std::move(thread));
  }

  /// Adds a named downstream consumer and wires all current handles as its
  /// dependencies.
  template<typename Handler>
  [[nodiscard]] auto then(std::string name,
                          Handler&& /*handler*/,
                          runtime::thread_policy thread = {})
    -> event_handler_group
  {
    const auto handle = add_configured_downstream_consumer<Handler>(
      std::move(name), std::move(thread), [](handle_type) {});

    return event_handler_group{ *topology_, { handle } };
  }

  /// Adds multiple downstream consumers in parallel and returns a group
  /// spanning all of them.
  template<typename Handler1, typename Handler2, typename... Handlers>
  [[nodiscard]] auto then(Handler1&& /*handler1*/,
                          Handler2&& /*handler2*/,
                          Handlers&&... /*handlers*/) -> event_handler_group
  {
    std::vector<handle_type> created{};
    created.reserve(2 + sizeof...(Handlers));

    append_handler<Handler1>(created);
    append_handler<Handler2>(created);
    (append_handler<Handlers>(created), ...);

    return event_handler_group{ *topology_, std::move(created) };
  }

  /// Adds a rewindable downstream consumer and records the rewind strategy
  /// type for review.
  template<typename RewindStrategy, typename Handler>
  [[nodiscard]] auto then_rewindable(RewindStrategy&& /*rewind_strategy*/,
                                     Handler&& /*handler*/,
                                     runtime::thread_policy thread = {})
    -> event_handler_group
  {
    return then_rewindable<Handler>(detail::default_type_name<Handler>(),
                                    detail::default_type_name<RewindStrategy>(),
                                    std::move(thread));
  }

  /// Adds a named rewindable downstream consumer and records the rewind
  /// strategy type for review.
  template<typename Handler>
  [[nodiscard]] auto then_rewindable(std::string name,
                                     std::string rewind_strategy_type_name,
                                     runtime::thread_policy thread = {})
    -> event_handler_group
  {
    const auto handle = add_configured_downstream_consumer<Handler>(
      std::move(name),
      std::move(thread),
      [this, rewind_strategy_type_name = std::move(rewind_strategy_type_name)](
        handle_type handle) mutable {
        topology_->set_rewind_strategy(handle,
                                       std::move(rewind_strategy_type_name));
      });
    return event_handler_group{ *topology_, { handle } };
  }

  /// Adds one or more custom event processors using processor-factory metadata
  /// instead of handler metadata.
  template<typename Factory1, typename... Factories>
  [[nodiscard]] auto then_event_processors(Factory1&& /*factory1*/,
                                           Factories&&... /*factories*/)
    -> event_handler_group
  {
    std::vector<handle_type> created{};
    created.reserve(1 + sizeof...(Factories));

    append_event_processor<Factory1>(created);
    (append_event_processor<Factories>(created), ...);

    return event_handler_group{ *topology_, std::move(created) };
  }

  /// Compatibility synonym for `then(handler, thread)`.
  template<typename Handler>
  [[nodiscard]] auto handle_events_with(Handler&& handler,
                                        runtime::thread_policy thread = {})
    -> event_handler_group
  {
    return then(std::forward<Handler>(handler), std::move(thread));
  }

  /// Compatibility synonym for `then(name, handler, thread)`.
  template<typename Handler>
  [[nodiscard]] auto handle_events_with(std::string name,
                                        Handler&& handler,
                                        runtime::thread_policy thread = {})
    -> event_handler_group
  {
    return then(
      std::move(name), std::forward<Handler>(handler), std::move(thread));
  }

  /// Compatibility synonym for `then(handler1, handler2, ...)`.
  template<typename Handler1, typename Handler2, typename... Handlers>
  [[nodiscard]] auto handle_events_with(Handler1&& handler1,
                                        Handler2&& handler2,
                                        Handlers&&... handlers)
    -> event_handler_group
  {
    return then(std::forward<Handler1>(handler1),
                std::forward<Handler2>(handler2),
                std::forward<Handlers>(handlers)...);
  }

  /// Adds rewindable downstream handlers that share the same rewind-strategy
  /// metadata.
  template<typename RewindStrategy, typename Handler1, typename... Handlers>
  [[nodiscard]] auto handle_rewindable_events_with(
    RewindStrategy&& /*rewind_strategy*/,
    Handler1&& /*handler1*/,
    Handlers&&... /*handlers*/) -> event_handler_group
  {
    std::vector<handle_type> created{};
    created.reserve(1 + sizeof...(Handlers));

    append_rewindable_handler<RewindStrategy, Handler1>(created);
    (append_rewindable_handler<RewindStrategy, Handlers>(created), ...);

    return event_handler_group{ *topology_, std::move(created) };
  }

  /// Compatibility synonym for `then_event_processors(...)`.
  template<typename Factory1, typename... Factories>
  [[nodiscard]] auto handle_event_processors_with(Factory1&& factory1,
                                                  Factories&&... factories)
    -> event_handler_group
  {
    return then_event_processors(std::forward<Factory1>(factory1),
                                 std::forward<Factories>(factories)...);
  }

  /// Associates an exception-handler type with every consumer currently
  /// represented by this group.
  template<typename ExceptionHandler>
  auto with_exception_handler(ExceptionHandler&& /*exception_handler*/)
    -> event_handler_group&
  {
    return with_exception_handler(
      detail::default_type_name<ExceptionHandler>());
  }

  /// Associates a named exception-handler type with every consumer currently
  /// represented by this group.
  auto with_exception_handler(std::string exception_handler_type_name)
    -> event_handler_group&
  {
    return with_each_handle([&](handle_type handle) {
      topology_->set_exception_handler(handle, exception_handler_type_name);
    });
  }

  /// Associates a rewind-strategy type with every consumer currently
  /// represented by this group.
  template<typename RewindStrategy>
  auto with_rewind_strategy(RewindStrategy&& /*rewind_strategy*/)
    -> event_handler_group&
  {
    return with_rewind_strategy(detail::default_type_name<RewindStrategy>());
  }

  /// Associates a named rewind-strategy type with every consumer currently
  /// represented by this group.
  auto with_rewind_strategy(std::string rewind_strategy_type_name)
    -> event_handler_group&
  {
    return with_each_handle([&](handle_type handle) {
      topology_->set_rewind_strategy(handle, rewind_strategy_type_name);
    });
  }

  /// Returns a new group that combines the handles from both dependency
  /// groups.
  [[nodiscard]] auto and_with(const event_handler_group& other) const
    -> event_handler_group
  {
    auto combined = handles_;
    combined.insert(
      std::end(combined), std::begin(other.handles_), std::end(other.handles_));
    return event_handler_group{ *topology_, std::move(combined) };
  }

  /// Returns the topology node handles represented by this dependency group.
  [[nodiscard]] auto handles() const noexcept -> const std::vector<handle_type>&
  {
    return handles_;
  }

private:
  void add_dependencies(handle_type downstream)
  {
    for (const auto upstream : handles_) {
      topology_->after(upstream, downstream);
    }
  }

  template<typename Configure>
  auto with_each_handle(const Configure& configure) -> event_handler_group&
  {
    for (const auto handle : handles_) {
      configure(handle);
    }
    return *this;
  }

  template<typename Configure>
  auto add_configured_downstream_consumer(std::string name,
                                          std::string handler_type_name,
                                          runtime::thread_policy thread,
                                          const Configure& configure)
    -> handle_type
  {
    const auto handle = topology_->add_consumer(
      std::move(name), std::move(handler_type_name), std::move(thread));
    add_dependencies(handle);
    configure(handle);
    return handle;
  }

  template<typename Handler, typename Configure>
  auto add_configured_downstream_consumer(std::string name,
                                          runtime::thread_policy thread,
                                          Configure&& configure) -> handle_type
  {
    return add_configured_downstream_consumer(
      std::move(name),
      detail::default_type_name<Handler>(),
      std::move(thread),
      std::forward<Configure>(configure));
  }

  template<typename Configure>
  void append_configured_consumer(std::vector<handle_type>& created,
                                  std::string name,
                                  std::string handler_type_name,
                                  Configure&& configure)
  {
    const auto handle =
      add_configured_downstream_consumer(std::move(name),
                                         std::move(handler_type_name),
                                         {},
                                         std::forward<Configure>(configure));
    created.push_back(handle);
  }

  template<typename Factory>
  void append_event_processor(std::vector<handle_type>& created)
  {
    append_configured_consumer(created,
                               detail::default_type_name<Factory>(),
                               {},
                               [this](handle_type handle) {
                                 topology_->set_processor_factory(
                                   handle,
                                   detail::default_type_name<Factory>());
                               });
  }

  template<typename Handler>
  void append_handler(std::vector<handle_type>& created)
  {
    append_configured_consumer(created,
                               detail::default_type_name<Handler>(),
                               detail::default_type_name<Handler>(),
                               [](handle_type) {});
  }

  template<typename RewindStrategy, typename Handler>
  void append_rewindable_handler(std::vector<handle_type>& created)
  {
    append_configured_consumer(created,
                               detail::default_type_name<Handler>(),
                               detail::default_type_name<Handler>(),
                               [this](handle_type handle) {
                                 topology_->set_rewind_strategy(
                                   handle,
                                   detail::default_type_name<RewindStrategy>());
                               });
  }

  topology_type* topology_{};
  std::vector<handle_type> handles_;
};

} // namespace disruptor::dsl

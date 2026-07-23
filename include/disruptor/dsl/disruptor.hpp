#pragma once

#include <chrono>
#include <disruptor/core/producer_policy.hpp>
#include <disruptor/core/ring_buffer.hpp>
#include <disruptor/dsl/event_handler_group.hpp>
#include <disruptor/dsl/type_name.hpp>
#include <disruptor/runtime/disruptor_runtime.hpp>
#include <disruptor/runtime/thread_policy.hpp>
#include <disruptor/topology/topology_builder.hpp>
#include <disruptor/wait_strategies/blocking_wait_strategy.hpp>
#include <functional>
#include <initializer_list>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace disruptor::dsl {

template<typename Event,
         typename ProducerPolicy = core::multi_producer_policy,
         typename WaitStrategy = wait_strategies::blocking_wait_strategy,
         typename Traits = core::default_ring_buffer_traits<Event>>
class disruptor
{
public:
  using ring_buffer_type = core::
    ring_buffer<Event, core::sequencer<ProducerPolicy, WaitStrategy>, Traits>;
  using topology_type = topology::topology<Event>;
  using event_handler_group_type = event_handler_group<Event>;
  using event_factory = std::function<Event()>;
  using handle_type = topology::node_handle;

  /// Creates a DSL facade over a ring buffer and its companion topology graph.
  explicit disruptor(event_factory event_factory,
                     Traits::size_type ring_buffer_size,
                     WaitStrategy wait_strategy = {})
    : ring_buffer_{ std::move(event_factory), ring_buffer_size, wait_strategy }
    , topology_{ ring_buffer_size, core::producer_mode_for<ProducerPolicy> }
  {
  }

  /// Adds a root consumer with an inferred type-based display name.
  template<typename Handler>
  [[nodiscard]] auto handle_events_with(Handler&& handler,
                                        runtime::thread_policy thread = {})
    -> event_handler_group_type
  {
    return handle_events_with(detail::default_type_name<Handler>(),
                              std::forward<Handler>(handler),
                              std::move(thread));
  }

  /// Adds a named root consumer to the topology.
  template<typename Handler>
  [[nodiscard]] auto handle_events_with(std::string name,
                                        Handler&& /*handler*/,
                                        runtime::thread_policy thread = {})
    -> event_handler_group_type
  {
    const auto handle = add_root_consumer<Handler>(
      std::move(name), std::move(thread), [](handle_type) {});

    return event_handler_group_type{ topology_, { handle } };
  }

  /// Adds multiple root consumers in parallel and returns a group spanning all
  /// of them.
  template<typename Handler1, typename Handler2, typename... Handlers>
  [[nodiscard]] auto handle_events_with(Handler1&& /*handler1*/,
                                        Handler2&& /*handler2*/,
                                        Handlers&&... /*handlers*/)
    -> event_handler_group_type
  {
    std::vector<handle_type> handles{};
    handles.reserve(2 + sizeof...(Handlers));

    append_root_handler<Handler1>(handles);
    append_root_handler<Handler2>(handles);
    (append_root_handler<Handlers>(handles), ...);

    return event_handler_group_type{ topology_, std::move(handles) };
  }

  /// Adds rewindable root consumers that share the same rewind-strategy
  /// metadata.
  template<typename RewindStrategy, typename Handler1, typename... Handlers>
  [[nodiscard]] auto handle_rewindable_events_with(
    RewindStrategy&& /*rewind_strategy*/,
    Handler1&& /*handler1*/,
    Handlers&&... /*handlers*/) -> event_handler_group_type
  {
    std::vector<handle_type> handles{};
    handles.reserve(1 + sizeof...(Handlers));

    append_root_rewindable_handler<RewindStrategy, Handler1>(handles);
    (append_root_rewindable_handler<RewindStrategy, Handlers>(handles), ...);

    return event_handler_group_type{ topology_, std::move(handles) };
  }

  /// Adds one or more custom event processors using processor-factory metadata
  /// instead of handler metadata.
  template<typename Factory1, typename... Factories>
  [[nodiscard]] auto handle_event_processors_with(Factory1&& /*factory1*/,
                                                  Factories&&... /*factories*/)
    -> event_handler_group_type
  {
    std::vector<handle_type> handles{};
    handles.reserve(1 + sizeof...(Factories));

    append_root_event_processor<Factory1>(handles);
    (append_root_event_processor<Factories>(handles), ...);

    return event_handler_group_type{ topology_, std::move(handles) };
  }

  /// Starts a dependency chain from an existing event-handler group.
  [[nodiscard]] auto after(const event_handler_group_type& group)
    -> event_handler_group_type
  {
    return event_handler_group_type{ topology_, group.handles() };
  }

  /// Starts a dependency chain from a single existing topology node.
  [[nodiscard]] auto after(topology::node_handle handle)
    -> event_handler_group_type
  {
    return event_handler_group_type{ topology_, { handle } };
  }

  /// Starts a dependency chain from multiple existing topology nodes.
  [[nodiscard]] auto after(std::initializer_list<topology::node_handle> handles)
    -> event_handler_group_type
  {
    return event_handler_group_type{
      topology_, std::vector<topology::node_handle>{ handles }
    };
  }

  /// Adds a producer node to the topology description.
  [[nodiscard]] auto add_producer(std::string name = "producer")
    -> topology::node_handle
  {
    return topology_.add_producer(std::move(name));
  }

  /// Publishes a single event through the underlying ring buffer.
  template<typename Translator, typename... Args>
  void publish_event(Translator&& translator, Args&&... args)
  {
    ring_buffer_.publish_event(std::forward<Translator>(translator),
                               std::forward<Args>(args)...);
  }

  /// Attempts a translated publish and returns false if capacity is exhausted.
  template<typename Translator, typename... Args>
  [[nodiscard]] auto try_publish_event(Translator&& translator, Args&&... args)
    -> bool
  {
    return ring_buffer_.try_publish_event(std::forward<Translator>(translator),
                                          std::forward<Args>(args)...);
  }

  /// Publishes a batch of translated events through the underlying ring
  /// buffer.
  template<std::ranges::input_range Translators>
  void publish_events(Translators&& translators)
  {
    ring_buffer_.publish_events(std::forward<Translators>(translators));
  }

  /// Publishes a subrange of translated events through the underlying ring
  /// buffer.
  template<std::ranges::input_range Translators>
  void publish_events(Translators&& translators,
                      Traits::size_type batch_starts_at,
                      Traits::size_type batch_size)
  {
    ring_buffer_.publish_events(
      std::forward<Translators>(translators), batch_starts_at, batch_size);
  }

  /// Attempts to publish a batch of translated events and returns false on
  /// insufficient capacity.
  template<std::ranges::input_range Translators>
  [[nodiscard]] auto try_publish_events(Translators&& translators) -> bool
  {
    return ring_buffer_.try_publish_events(
      std::forward<Translators>(translators));
  }

  /// Attempts to publish a subrange of translated events and returns false on
  /// insufficient capacity.
  template<std::ranges::input_range Translators>
  [[nodiscard]] auto try_publish_events(Translators&& translators,
                                        Traits::size_type batch_starts_at,
                                        Traits::size_type batch_size) -> bool
  {
    return ring_buffer_.try_publish_events(
      std::forward<Translators>(translators), batch_starts_at, batch_size);
  }

  /// Records the default exception-handler type that should apply to
  /// processors without an override.
  template<typename ExceptionHandler>
  void set_default_exception_handler(ExceptionHandler&& /*exception_handler*/)
  {
    default_exception_handler_type_name_ =
      detail::default_type_name<ExceptionHandler>();
  }

  /// Returns the descriptive type name for the configured default exception
  /// handler, if any.
  [[nodiscard]] auto default_exception_handler_type_name() const noexcept
    -> const std::string&
  {
    return default_exception_handler_type_name_;
  }

  /// Marks the DSL as started and returns the configured ring buffer.
  [[nodiscard]] auto start() -> ring_buffer_type&
  {
    runtime_.start();
    started_ = true;
    return ring_buffer_;
  }

  /// Halts the runtime-owned consumers and marks the DSL as stopped.
  void halt()
  {
    runtime_.halt();
    started_ = false;
  }

  /// Shuts down runtime-owned consumers and marks the DSL as stopped.
  void shutdown()
  {
    runtime_.shutdown();
    started_ = false;
  }

  /// Attempts a timed shutdown and reports whether the runtime stopped within
  /// the requested duration.
  template<typename Rep, typename Period>
  [[nodiscard]] auto shutdown(std::chrono::duration<Rep, Period> timeout)
    -> bool
  {
    started_ = false;
    return runtime_.shutdown(timeout);
  }

  /// Reports whether `start()` has been called on this facade.
  [[nodiscard]] auto has_started() const noexcept -> bool { return started_; }

  /// Returns the highest published sequence visible on the ring buffer.
  [[nodiscard]] auto get_cursor() const noexcept
    -> ring_buffer_type::sequence_value_type
  {
    return ring_buffer_.cursor();
  }

  /// Returns the configured ring-buffer size.
  [[nodiscard]] auto get_buffer_size() const noexcept -> Traits::size_type
  {
    return ring_buffer_.buffer_size();
  }

  /// Returns the event currently stored at the supplied sequence.
  [[nodiscard]] auto get(
    ring_buffer_type::sequence_value_type sequence) noexcept -> Event&
  {
    return ring_buffer_.get(sequence);
  }

  /// Compatibility alias for `ring_buffer()`.
  [[nodiscard]] auto get_ring_buffer() noexcept -> ring_buffer_type&
  {
    return ring_buffer_;
  }

  /// Compatibility alias for `ring_buffer()`.
  [[nodiscard]] auto get_ring_buffer() const noexcept -> const ring_buffer_type&
  {
    return ring_buffer_;
  }

  /// Builds an immutable snapshot of the configured topology for inspection.
  [[nodiscard]] auto build_topology() const -> topology::compiled_topology
  {
    return topology_.build();
  }

  /// Returns the runtime helper used to own consumer threads.
  [[nodiscard]] auto runtime() noexcept -> runtime::disruptor_runtime&
  {
    return runtime_;
  }

  /// Returns the runtime helper used to own consumer threads.
  [[nodiscard]] auto runtime() const noexcept
    -> const runtime::disruptor_runtime&
  {
    return runtime_;
  }

  /// Returns the underlying ring buffer.
  [[nodiscard]] auto ring_buffer() noexcept -> ring_buffer_type&
  {
    return ring_buffer_;
  }

  /// Returns the underlying ring buffer.
  [[nodiscard]] auto ring_buffer() const noexcept -> const ring_buffer_type&
  {
    return ring_buffer_;
  }

  /// Returns the mutable topology model used by this DSL facade.
  [[nodiscard]] auto topology() noexcept -> topology_type& { return topology_; }

  /// Returns the mutable topology model used by this DSL facade.
  [[nodiscard]] auto topology() const noexcept -> const topology_type&
  {
    return topology_;
  }

private:
  template<typename Configure>
  auto add_root_consumer(std::string name,
                         std::string handler_type_name,
                         runtime::thread_policy thread,
                         const Configure& configure) -> handle_type
  {
    const auto handle = topology_.add_consumer(
      std::move(name), std::move(handler_type_name), std::move(thread));
    configure(handle);
    return handle;
  }

  template<typename Handler, typename Configure>
  auto add_root_consumer(std::string name,
                         runtime::thread_policy thread,
                         Configure&& configure) -> handle_type
  {
    return add_root_consumer(std::move(name),
                             detail::default_type_name<Handler>(),
                             std::move(thread),
                             std::forward<Configure>(configure));
  }

  template<typename Configure>
  void append_root_consumer(std::vector<handle_type>& handles,
                            std::string name,
                            std::string handler_type_name,
                            Configure&& configure)
  {
    handles.push_back(add_root_consumer(std::move(name),
                                        std::move(handler_type_name),
                                        {},
                                        std::forward<Configure>(configure)));
  }

  template<typename Handler>
  void append_root_handler(std::vector<handle_type>& handles)
  {
    append_root_consumer(handles,
                         detail::default_type_name<Handler>(),
                         detail::default_type_name<Handler>(),
                         [](handle_type) {});
  }

  template<typename RewindStrategy, typename Handler>
  void append_root_rewindable_handler(std::vector<handle_type>& handles)
  {
    append_root_consumer(handles,
                         detail::default_type_name<Handler>(),
                         detail::default_type_name<Handler>(),
                         [this](handle_type handle) {
                           topology_.set_rewind_strategy(
                             handle,
                             detail::default_type_name<RewindStrategy>());
                         });
  }

  template<typename Factory>
  void append_root_event_processor(std::vector<handle_type>& handles)
  {
    append_root_consumer(handles,
                         detail::default_type_name<Factory>(),
                         {},
                         [this](handle_type handle) {
                           topology_.set_processor_factory(
                             handle, detail::default_type_name<Factory>());
                         });
  }

  ring_buffer_type ring_buffer_;
  topology_type topology_;
  runtime::disruptor_runtime runtime_;
  bool started_{};
  std::string default_exception_handler_type_name_;
};

} // namespace disruptor::dsl

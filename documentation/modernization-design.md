# Disruptor++ Modernization Design Notes

## Purpose

These notes capture the current design direction for a modern C++ implementation of the LMAX Disruptor. The goal is to preserve the recognizable Disruptor vocabulary while making the API and implementation feel idiomatic, explicit, and performant in modern C++.

## Goals

- Preserve the core Disruptor mental model and vocabulary.
- Favor idiomatic modern C++ over a literal Java-to-C++ port.
- Keep the hot path statically typed and free of dynamic polymorphism.
- Use policy-based and traits-based design where it materially improves clarity or performance.
- Make common runtime concerns, including thread affinity and consumer dependency graphs, easy to express.

## Core Vocabulary To Preserve

The following terms should remain recognizable in both the public API and the documentation:

- `sequence`
- `sequencer`
- `ring_buffer`
- `sequence_barrier`
- `batch_event_processor`
- `wait_strategy`
- `producer_mode`
- `gating_sequence`

The naming style may shift toward idiomatic C++ conventions, but the concepts should remain aligned with the original Disruptor model.

## Primary Design Principles

### Static Core, Dynamic Edges

The latency-sensitive data plane should avoid dynamic polymorphism. The core types should primarily use templates, policies, and traits so the compiler can inline hot-path operations and optimize memory ordering and layout decisions.

Type erasure can still be useful, but it should be contained to control-plane or convenience layers such as:

- topology construction
- heterogeneous registries
- optional facade APIs
- integration boundaries

Per-event dispatch in the processing loop should remain monomorphic by default.

### Value Semantics And Explicit Ownership

The design should prefer:

- stack ownership when practical
- `std::unique_ptr` at ownership boundaries
- non-owning references or views for wiring components together
- RAII for lifecycle management

The library should avoid unnecessary shared ownership and avoid APIs that obscure thread or object lifetime.

### Clear Memory Model

The concurrency model should be expressed directly in C++ terms:

- `std::atomic`
- explicit memory ordering
- clearly documented publication and visibility guarantees

The implementation should not mimic Java idioms when a clearer C++ expression exists.

## Policies And Traits

Policy-based and traits-based design should be used deliberately.

### Policies

Policies should represent meaningful behavioral variation, for example:

- `producer_policy`
- `wait_strategy`
- `backoff_policy`
- `exception_policy`
- `thread_policy`

### Traits

Traits should capture structural or platform-oriented facts, for example:

- sequence value type
- cache line size fallback
- padding and alignment rules
- event storage behavior
- event construction strategy

### Constraint

Avoid policy explosion. If a customization point does not materially affect correctness, composition, or performance, it should probably be a fixed design choice with a sensible default instead of a new policy type.

## Proposed Core Type Direction

The exact template surface can evolve, but the following shape is a useful starting point:

- `sequence<Traits = default_sequence_traits>`
- `sequencer<ProducerPolicy, Traits = default_sequencer_traits>`
- `ring_buffer<T, Sequencer, StoragePolicy = default_storage_policy<T>>`
- `sequence_barrier<WaitStrategy, Traits = default_barrier_traits>`
- `batch_event_processor<Handler, Barrier, Traits = default_processor_traits>`

This keeps the hot path static while leaving room for clear specialization where needed.

## Event Handling Model

The default event handling model should favor callables over inheritance.

Instead of requiring users to derive from interface types, the library should accept handlers that satisfy the expected callable contract, for example:

```cpp
void(Event&, sequence, bool) noexcept
```

Optional erased wrappers may still exist for ergonomic integration APIs, but they should not define the primary performance-oriented path.

## Publishing Model

Publishing should be hard to misuse. A modern C++ API can improve safety by making claim and publish flow explicit, for example through a lightweight RAII claim object:

```cpp
auto claim = ring.claim();
claim.get().value = 42;
claim.publish();
```

This keeps the sequencing model visible while reducing the risk of partially completed publication logic.

## Cache Line And Layout Strategy

Cache behavior should be treated as a type and layout concern, not as an afterthought and not as something that depends on build flags alone.

The implementation should:

- use `alignas(std::hardware_destructive_interference_size)` where available
- provide a sensible fallback such as `64` when needed
- isolate hot atomics that are updated by different threads
- use padded sequence and cursor representations where beneficial
- add compile-time layout assertions where possible
- back layout decisions with benchmarks

False sharing avoidance should be a first-class design concern.

## Thread Runtime, Affinity, And Placement

Affinity should apply to processor threads or runtime-owned worker threads, not to the `disruptor` object itself.

A runtime-oriented `thread_policy` should be able to express:

- CPU affinity
- thread name
- scheduling priority where supported
- NUMA placement where relevant

The API should make affinity easy to request but honest about portability. On platforms where affinity is weak or only partially supported, the result should be reported clearly rather than silently ignored.

The runtime layer should also use modern thread management primitives such as:

- `std::jthread`
- `std::stop_token`

This keeps startup and shutdown explicit and composable.

## Wait Strategy Direction

Wait strategies remain a major extension point and should compose naturally with runtime decisions.

Examples:

- pinned dedicated core: spin or backoff-heavy strategies
- shared core: yield or block-oriented strategies

Modern implementations should consider C++20 facilities such as `atomic::wait` and `atomic::notify_*` where they are a good fit, while still allowing specialized strategies for ultra-low-latency cases.

## Topology Facade

The library should offer a facade for declaratively building common Disruptor topologies.

That facade should make it easy to express:

- one or more producers
- one or more consumers
- fan-out from producers to multiple consumers
- dependency ordering between consumers
- multi-stage pipelines
- consumer groups that must all complete before downstream work proceeds

An example shape:

```cpp
auto topo = disruptor::topology<Event>{1024, multi_producer{}};

auto journal = topo.handle_with("journal", journal_handler, on_cpu(2));
auto replicate = topo.handle_with("replicate", replicate_handler, on_cpu(3));
auto app = topo.after(journal, replicate)
               .then("app", app_handler, on_cpu(4));

auto runtime = topo.build();
auto publisher = runtime.publisher();
```

### Topology Responsibilities

The facade should:

- validate the consumer dependency graph as a DAG
- reject cycles and invalid references
- produce the correct gating sequence relationships
- make the common setup path concise

### Topology Modes To Support

The topology API should support the following architectural modes without forcing users into a single global graph design:

- a single Disruptor representing one coherent ordered pipeline over a shared event envelope
- multiple Disruptors representing operationally isolated subgraphs with independent backpressure and latency behavior
- a hybrid model where a shared ingress or ordering-preserving stage fans out into downstream Disruptors that can progress independently

This matters because logically independent subgraphs are not always operationally independent when they share the same ring and the same gating relationships. The topology layer should make that tradeoff visible and give users a straightforward way to choose between shared ordering and isolated execution.

For graphs that use the same event type across the entire system, the API should still make it easy to compose multiple topologies around that shared event type rather than implying that a single ring is always the correct deployment model.

### Performance Boundary

The facade may use limited type erasure internally during construction if that materially improves ergonomics. That is acceptable because topology construction is a control-plane activity, not the steady-state event path.

## Suggested Separation Of Layers

The library should likely be organized into three conceptual layers:

### 1. Concurrency Core

This layer contains the sequencing, publication, visibility, and wait logic. It should be minimal, explicit, and performance-oriented.

### 2. Runtime Layer

This layer owns threads, affinity, shutdown, and processor orchestration.

### 3. Topology And Ergonomics Layer

This layer offers builders, aliases, convenience wrappers, and optional erased integration points.

Keeping these layers separate allows the internals to remain sharp without forcing low-level concerns into every user-facing API.

## Non-Goals

The modernization effort should not:

- turn the library into a coroutine-first abstraction
- hide the Disruptor model behind a generic channel or queue interface
- rely on dynamic polymorphism in the hot loop
- introduce excessive customization that harms readability or compile times

The aim is not novelty for its own sake. The aim is a C++-native Disruptor that remains recognizably a Disruptor.

## Summary

The preferred direction is:

- recognizable Disruptor vocabulary
- static, policy-based core
- traits for layout and structural facts
- type erasure only at the edges
- first-class thread runtime and affinity support
- an ergonomic topology builder for producers, consumers, and dependency ordering

This should provide a strong foundation for a modern, idiomatic, and high-performance C++ implementation.

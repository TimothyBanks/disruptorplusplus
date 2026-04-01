# Disruptor++ API Parity Checklist

## Purpose

This document tracks the recognizable API surface we want to preserve from:

- `LMAX-Exchange/disruptor`
- `Abc-Arbitrage/Disruptor-cpp`

The goal is not literal parity. The goal is to preserve the important Disruptor vocabulary and capabilities while reshaping the API into something more idiomatic for modern C++.

## Status Guide

- `Scaffolded`: a named type or API surface exists in this repository and is ready for design review.
- `Partial`: some shape exists, but it is incomplete or intentionally simplified.
- `Deferred`: intentionally not scaffolded yet, or likely to be represented by a different modern C++ abstraction.

## Core Types

- `sequence`: `Scaffolded`
- `sequencer`: `Scaffolded`
- `single_producer_sequencer`: `Scaffolded`
- `multi_producer_sequencer`: `Scaffolded`
- `sequence_barrier`: `Scaffolded`
- `ring_buffer`: `Scaffolded`
- `wait_strategy`: `Scaffolded`
- `producer_mode` / producer policy split: `Scaffolded`
- cacheline and padding traits: `Scaffolded`
- sequencer, barrier, ring, and processor traits: `Scaffolded`

## Publishing Surface

- `next`, `tryNext`, `publish`, `publish(lo, hi)`: `Scaffolded`
- claim-style publication flow: `Scaffolded`
- `claimAndGetPreallocated`: `Scaffolded`
- `isAvailable` / publication visibility queries: `Partial`
- translator-based `publishEvent` / `tryPublishEvent`: `Scaffolded`
- batch-style `publishEvents` / `tryPublishEvents`: `Scaffolded`
- richer translator overload families from Java/C++ ports: `Scaffolded`

## Consumption Surface

- `batch_event_processor`: `Scaffolded`
- event handler callable contract: `Scaffolded`
- lifecycle callbacks like `on_start` / `on_shutdown`: `Scaffolded`
- timeout callback shape: `Scaffolded`
- exception handler customization point: `Scaffolded`
- batch event processor builder: `Scaffolded`
- rewind-oriented APIs from newer LMAX releases: `Scaffolded`

## Polling

- `event_poller`: `Scaffolded`
- `poll_state`: `Scaffolded`
- `ring_buffer::new_poller(...)`: `Scaffolded`
- fixed sequence grouping for gating: `Scaffolded`

## DSL And Builder Layer

- `dsl::disruptor`: `Scaffolded`
- `event_handler_group`: `Scaffolded`
- `handle_events_with(...)`: `Scaffolded`
- `after(...)`: `Scaffolded`
- chain-style `then(...)`: `Scaffolded`
- combining dependency groups: `Scaffolded`
- `start`, `halt`, `shutdown`, `has_started`: `Scaffolded`
- topology-driven design review surface: `Scaffolded`
- full `ConsumerRepository`-style runtime orchestration: `Deferred`
- modernized per-group exception-handler customization: `Scaffolded`
- event processor factory wiring at parity level: `Scaffolded`

## Runtime Layer

- `thread_policy`: `Scaffolded`
- CPU affinity configuration: `Scaffolded`
- scheduling priority configuration: `Scaffolded`
- NUMA placement expression: `Scaffolded`
- runtime thread orchestration wrapper: `Scaffolded`
- timed shutdown API surface: `Scaffolded`
- fully wired processor lifecycle runtime: `Partial`

## Topology Layer

- producer nodes: `Scaffolded`
- consumer nodes: `Scaffolded`
- dependency edges: `Scaffolded`
- shared-graph and multi-subgraph expression: `Scaffolded`
- compiled topology snapshot / review surface: `Scaffolded`
- consumer metadata for exception handlers, rewind strategies, and processor factories: `Scaffolded`
- full topology-to-runtime execution compilation: `Partial`

## Intentional Modern C++ Deviations

- Prefer callables and concepts over interface-heavy inheritance for handlers and translators.
- Prefer policy types and traits over Java-shaped runtime strategy interfaces in the hot path.
- Use RAII claim tokens for safer publication flow.
- Keep type erasure limited to the control plane and runtime facade layers.
- Accept that some Java names need C++-friendly spelling or alternatives.

One concrete example is `EventHandlerGroup.and(...)` from Java. Since `and` is a reserved token in C++, the modernized surface uses `and_with(...)` instead of forcing an unnatural workaround.

Another example is the Java `handleExceptionsFor(...).with(...)` pattern. The modernized surface uses group-oriented modifiers such as `with_exception_handler(...)` and a disruptor-level `set_default_exception_handler(...)` instead of preserving the Java helper object verbatim.

Likewise, Java/C++ translator overload explosions are represented by a smaller number of generic C++ entry points:

- `publish_events(translators)`
- `publish_events(translators, batch_starts_at, batch_size)`
- `publish_events(translator, tuple_like_argument_range)`
- `publish_events(translator, tuple_like_argument_range, batch_starts_at, batch_size)`

## Review Focus

The next review pass should focus on:

- naming and namespace choices
- which preserved nouns still feel too Java-shaped
- which DSL methods should exist verbatim and which should be replaced with more idiomatic C++ entry points
- which deferred items are actually worth keeping in a modern C++ design

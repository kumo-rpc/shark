# Shark Documentation

This directory contains the technical documentation for Shark.

The documentation is organized around the project's vision, architecture, shared data and compute model, runtime, compiler, serialization, and development process.

## Documentation Structure

```text
docs/
├── README.md
├── vision.md
├── architecture.md
├── application.md
├── compiler.md
├── serialization.md
├── model/
│   ├── data-model.md
│   ├── function-model.md
│   └── type-system.md
├── runtime/
│   └── execution-model.md
└── development/
    ├── implementation.md
    └── roadmap.md
```

## 1. Project Overview

| Document | Description |
|---|---|
| [Vision](vision.md) | Shark's long-term vision, positioning, design principles, and scope |
| [Architecture](architecture.md) | Overall architecture, subsystem responsibilities, and architectural boundaries |
| [Applications](application.md) | Application domains and how they reuse the common Data & Compute Model |

## 2. Core Model

The core model defines the shared semantic foundation used across the Compiler, Runtime, Serialization, and external integrations.

| Document | Description |
|---|---|
| [Type System](model/type-system.md) | TypeInfo, logical and physical types, type identity, and predicates |
| [Data Model](model/data-model.md) | Value, Row, Array, data representations, and physical encoding boundaries |
| [Function Model](model/function-model.md) | Function TypeInfo, Function Instance, Predicate, and Servlet |

## 3. Compiler and Runtime

These documents describe how Shark definitions and expressions are compiled and how computational operations are executed.

| Document | Description |
|---|---|
| [Compiler](compiler.md) | Source processing, semantic analysis, schema compilation, Typed IR, and code generation |
| [Execution Model](runtime/execution-model.md) | Runtime responsibilities, function dispatch, expression execution, and resource management |

## 4. Data Exchange

| Document | Description |
|---|---|
| [Serialization](serialization.md) | Type-driven serialization, data encoding, wire representation, and compatibility |

## 5. Development

These documents describe how the architecture is translated into engineering work.

| Document | Description |
|---|---|
| [Implementation Guide](development/implementation.md) | Implementation principles, component boundaries, testing, and engineering constraints |
| [Roadmap](development/roadmap.md) | Development phases, deliverables, dependencies, and acceptance criteria |

## Recommended Reading Order

For readers who are new to Shark:

1. [Vision](vision.md) — Understand the project's purpose and direction.
2. [Architecture](architecture.md) — Understand the overall system structure.
3. [Type System](model/type-system.md) — Understand the shared type foundation.
4. [Data Model](model/data-model.md) — Understand the fundamental data representations.
5. [Function Model](model/function-model.md) — Understand function semantics and implementations.
6. [Compiler](compiler.md) — Understand how schemas and expressions are compiled.
7. [Execution Model](runtime/execution-model.md) — Understand runtime execution.
8. [Serialization](serialization.md) — Understand data exchange and encoding.
9. [Applications](application.md) — Understand how the model supports different application domains.
10. [Implementation Guide](development/implementation.md) and [Roadmap](development/roadmap.md) — Understand implementation strategy and development priorities.

## Documentation Conventions

### Architecture Versus Implementation

Architecture documents describe responsibilities, semantic contracts, and intended system boundaries.

Implementation documents describe engineering practices and development priorities.

An architectural capability should not be interpreted as an existing implementation unless its implementation status is explicitly confirmed.

### Logical Semantics Versus Physical Representation

The documentation distinguishes logical type semantics from physical types, memory layouts, encodings, and serialization formats.

These concepts are related but are not interchangeable.

### Current Status Versus Long-Term Direction

Shark is under active development.

Some documents describe established design decisions, while others describe capabilities that are still being developed.

Statements about long-term direction should not be interpreted as claims of current implementation completeness.

## Documentation Maintenance

Documentation should evolve alongside the implementation.

Changes to shared semantic contracts should be reflected in all affected documents.

When implementation and documentation diverge, the discrepancy should be resolved explicitly rather than allowing inconsistent definitions to accumulate.

# Shark Development Roadmap

## 1. Purpose

This document defines the development roadmap for Shark.

It translates the project's architecture and implementation principles into a sequence of development phases with explicit objectives and deliverables.

The roadmap is organized around architectural dependencies rather than calendar dates.

Each phase establishes capabilities required by subsequent phases. Work may proceed in parallel when module contracts are sufficiently stable.

The roadmap describes intended development direction. A phase should not be considered complete merely because some of its components exist. Completion requires verifiable behavior and documented contracts.

## 2. Roadmap Principles

### 2.1 Dependency-Driven Development

Development should follow the dependencies of the shared Data & Compute Model.

The foundational model must be stable enough for Compiler, Runtime, and Serialization to consume consistently.

Higher-level application integrations should build on these capabilities rather than introduce independent semantic models.

### 2.2 Incremental Delivery

Each phase should produce usable and testable capabilities.

Avoid postponing all integration until the entire architecture is implemented.

The project should maintain working end-to-end workflows as the system evolves.

### 2.3 Explicit Completion Criteria

Each phase must have observable completion criteria.

A component being present in the repository does not necessarily mean its intended capability is complete.

Completion requires:

- Defined public contracts.
- Working implementation.
- Automated tests.
- Integration verification where applicable.
- Corresponding documentation.

### 2.4 Preserve Architectural Consistency

New capabilities must preserve the separation between:

- Logical type semantics.
- Runtime data representations.
- Physical layouts and encodings.
- Function semantics.
- Function implementations.
- Compilation.
- Execution.
- Serialization.

### 2.5 Avoid Premature Scope Expansion

Do not introduce a complete distributed execution system, general-purpose optimizer, GPU execution framework, or Agent platform before the foundational contracts are stable.

Prioritize reusable capabilities that support multiple application domains.

## 3. Development Phases

<text color="secondary" size="sm">The phases below describe the intended dependency sequence. They are not calendar-based milestones.</text>

## Phase 1: Stabilize the Semantic Foundation

### Objective

Establish TypeInfo, Data Model, and Function Model as consistent shared contracts.

These models are the foundation for all subsequent development.

### Scope

**Type System**

- Establish stable TypeInfo semantics.
- Define type identity requirements.
- Clarify logical type categories.
- Define the boundary between logical and physical types.
- Establish structured and composite type metadata.
- Define type relationships and constraint semantics.

**Data Model**

- Establish Value, Row, and Array contracts.
- Define their relationships with TypeInfo.
- Clarify data access responsibilities.
- Separate logical representation from physical layout.
- Establish the conceptual boundary between Array and its physical encodings.

**Function Model**

- Establish Function TypeInfo.
- Define Function Instance relationships.
- Define function signatures and type references.
- Clarify Predicate semantics.
- Establish Servlet as a function grouping mechanism.
- Define the relationship between logical functions and concrete implementations.

### Deliverables

- Stable TypeInfo contract.
- Stable Value, Row, and Array model.
- Stable Function TypeInfo contract.
- Function Instance association rules.
- Predicate and constraint semantics.
- Updated model documentation.
- Focused unit tests for foundational contracts.

### Acceptance Criteria

- Compiler and Runtime can refer to the same logical type definitions.
- Logical type identity is independent of physical representation.
- Value, Row, and Array have distinct and explicit responsibilities.
- Function TypeInfo is independent of Function Instance implementation details.
- Servlet has a clearly defined grouping responsibility.
- Core model contracts can be tested independently of application integrations.

## Phase 2: Consolidate Schema Compilation

### Objective

Establish a complete and predictable schema compilation workflow.

### Scope

- Consolidate AST and symbol resolution.
- Complete type binding.
- Complete generic binding and constraint evaluation.
- Establish consistent semantic validation.
- Resolve declaration dependencies.
- Construct stable TypeInfo and Function TypeInfo metadata.
- Define schema compilation outputs.
- Improve diagnostics and error reporting.
- Consolidate C++ code generation around semantic artifacts.

### Deliverables

- Stable Schema Compilation workflow.
- Consistent semantic binding.
- TypeInfo and Function TypeInfo construction.
- Dependency-aware compilation.
- Validated C++ generation.
- Compiler regression tests.
- Documented compiler output contracts.

### Acceptance Criteria

- Supported schema definitions compile deterministically.
- Invalid definitions produce meaningful diagnostics.
- Declaration ordering does not incorrectly determine dependency resolution.
- Generated artifacts are consistent with the semantic model.
- Compiler-internal source metadata is not confused with portable TypeInfo.
- Existing supported schemas remain compatible unless an intentional change is documented.

## Phase 3: Establish Typed IR

### Objective

Introduce a stable intermediate representation for typed computational expressions.

Typed IR provides the semantic bridge between compilation and execution.

### Scope

- Define core expression nodes.
- Associate expressions with TypeInfo.
- Reference Function TypeInfo in function calls.
- Represent expression dependencies.
- Validate expression types and function applicability.
- Establish IR construction.
- Introduce IR validation.
- Establish a basic Pass Manager.
- Prepare the C++ backend for IR-based code generation.

### Deliverables

- Typed IR data model.
- IR construction and validation.
- Function reference model.
- Initial IR Pass infrastructure.
- Initial expression compilation workflow.
- Tests for semantic correctness and IR transformations.

### Acceptance Criteria

- Typed expressions preserve resolved type information.
- Function calls reference logical Function TypeInfo rather than local Function Instances.
- Invalid expressions are rejected before execution.
- IR transformations preserve defined semantic invariants.
- Compiler and Runtime can exchange IR without depending on compiler-internal AST structures.
- Initial supported expressions can be compiled into a usable backend representation.

### Scope Boundary

This phase does not require a complete SSA architecture, LLVM integration, JIT compiler, or general-purpose optimizer.

The objective is a stable typed expression model, not a complete optimizing compiler.

## Phase 4: Consolidate Type-Driven Serialization

### Objective

Establish Serialization as a reusable subsystem driven by TypeInfo and data access contracts.

### Scope

- Consolidate Serializer responsibilities.
- Separate type traversal from format-specific encoding.
- Separate logical data representation from wire representation.
- Improve Value and Row serialization.
- Establish Array serialization.
- Clarify nested data handling.
- Define compatibility and schema evolution rules.
- Preserve existing supported formats.

### Deliverables

- Stable Serializer interface.
- Type-driven traversal.
- Serializer-owned encoding and decoding.
- Value and Row support.
- Array serialization foundation.
- Wire, JSON, TOML, and text format compatibility tests.
- Documented serialization compatibility rules.

### Acceptance Criteria

- Serializer can interpret supported types through TypeInfo.
- Generated objects provide data access rather than owning all format-specific serialization logic.
- Runtime memory layout is not treated as an external wire format.
- Existing supported serialization behavior is covered by regression tests.
- Array serialization does not require materializing an independent Value object for every element.
- Compatibility behavior is explicit and testable.

## Phase 5: Complete the Foundational Runtime

### Objective

Establish a reusable Runtime capable of interpreting types, accessing data, managing functions, and executing basic expressions.

### Scope

**Type Runtime**

- TypeInfo lookup and interpretation.
- Runtime type access contracts.
- Metadata lifecycle.

**Data Runtime**

- Value access.
- Row access.
- Array access.
- Data lifecycle management.
- Physical representation integration.

**Function Runtime**

- Function TypeInfo lookup.
- Function Instance registration.
- Instance discovery.
- Applicability evaluation.
- Instance selection.
- Invocation.

**Compute Runtime**

- Typed expression interpretation or execution.
- Function invocation.
- Intermediate result handling.
- Basic execution context management.

### Deliverables

- Runtime TypeInfo access.
- Data Runtime foundations.
- Function Registry.
- Function Instance lifecycle.
- Function dispatch.
- Basic expression execution.
- Runtime unit and integration tests.

### Acceptance Criteria

- Runtime can consume TypeInfo independently of compiler-internal structures.
- Function Instances cannot be registered without valid logical function definitions.
- Multiple implementations can be associated with one Function TypeInfo.
- Runtime can select an applicable implementation.
- Basic typed expressions can execute successfully.
- Runtime behavior is testable independently of a specific application framework.

## Phase 6: Introduce Array-Oriented Execution

### Objective

Make Array-oriented execution a first-class Runtime capability.

This phase extends basic execution toward efficient batch processing.

### Scope

- Define Array-oriented function invocation.
- Establish batch-oriented function contracts.
- Introduce scalar fallback.
- Process Array elements without unnecessary Value object materialization.
- Establish result Array construction.
- Introduce vectorized implementations.
- Explore physical encodings and execution compatibility.
- Establish correctness and performance benchmarks.

### Deliverables

- Array execution interfaces.
- Array-oriented Function Instances.
- Scalar fallback mechanism.
- Result construction.
- Initial vectorized execution implementations.
- Benchmark suite.
- Execution correctness tests.

### Acceptance Criteria

- Runtime can execute supported functions over Array inputs.
- Array-oriented implementations are preferred when applicable.
- Scalar fallback produces equivalent logical results.
- Results are written into the appropriate output representation.
- Execution correctness is independent of the selected implementation.
- Performance measurements can compare scalar and Array-oriented execution.

### Scope Boundary

SIMD, AVX2, AVX-512, GPU, and other hardware-specific implementations are implementation alternatives.

They do not introduce new logical function definitions when the semantics remain unchanged.

Hardware-specific backends should be added according to demonstrated requirements.

## Phase 7: Establish Integrated End-to-End Workflows

### Objective

Connect Compiler, Type System, Data Model, Serialization, and Runtime into complete workflows.

### Scope

- Schema compilation to TypeInfo.
- Generated data access.
- Type-driven serialization.
- Runtime TypeInfo lookup.
- Function registration and dispatch.
- Typed IR execution.
- Array-oriented processing.
- Cross-process data exchange.

### Deliverables

- Complete schema-to-runtime workflow.
- Complete serialization round trips.
- Typed expression execution workflow.
- Integrated test suites.
- Reference examples.
- Updated architecture and implementation documentation.

### Acceptance Criteria

- A schema can be compiled into artifacts consumable by Runtime.
- Runtime can interpret the associated TypeInfo.
- Data can be accessed and serialized consistently.
- Typed expressions can invoke registered functions.
- Array operations can execute through the Runtime.
- Integrated workflows are covered by automated tests.

This phase establishes the first cohesive Data & Compute foundation.

## Phase 8: Application Integrations

### Objective

Expose the shared model and execution capabilities to higher-level application domains.

Application integrations should reuse Shark's common contracts.

### 8.1 Traditional Programming

Scope:

- Schema and type integration.
- Generated language interfaces.
- Data access.
- Serialization.
- Runtime function access.

Acceptance criteria:

- External applications can consume Shark schemas and data.
- Generated interfaces preserve the shared logical type semantics.
- Serialization is independent of generated object layout.

### 8.2 Data Processing

Scope:

- Array-oriented execution integration.
- Reusable scalar and vectorized functions.
- Data exchange with processing engines.
- Integration with relational execution systems.

Acceptance criteria:

- Data processing systems can reuse Shark's type and function definitions.
- Array execution can support batch-oriented operations.
- SQL-specific relational semantics remain in the appropriate query layer.

### 8.3 AI Computing

Scope:

- Tensor TypeInfo.
- Tensor-related data access.
- Array-oriented function execution.
- Integration with existing AI frameworks.
- Hardware-specific execution integration where required.

Acceptance criteria:

- Tensor semantics are represented through the common type system.
- AI data can reuse the common data and function contracts.
- Existing AI frameworks retain responsibility for model lifecycle, training, automatic differentiation, and domain-specific graph execution.

### 8.4 Multimodal Computing

Scope:

- Image-related types and functions.
- Audio-related types and functions.
- Document-related types and functions.
- Binary data access and processing.
- Multimodal function grouping through Servlets.

Acceptance criteria:

- Multimodal data has explicit type semantics.
- Operations are exposed through registered functions.
- Binary representation alone is not treated as sufficient semantic information.
- Different modalities can reuse the common function and execution model.

## Phase 9: Distributed and Agent-Oriented Capabilities

### Objective

Extend the shared Data & Compute Model into distributed environments and AI Agent workflows.

This phase depends on stable metadata, serialization, function semantics, and Runtime interfaces.

### 9.1 Distributed Execution

Scope:

- Portable TypeInfo and Function TypeInfo.
- Cross-process metadata compatibility.
- Function capability discovery.
- Runtime-local Function Instances.
- Data exchange.
- Integration with distributed scheduling systems.

Acceptance criteria:

- Different nodes can interpret compatible logical type and function definitions.
- Local execution implementations can differ without changing logical semantics.
- Process-local resources are not serialized as portable function definitions.
- Data exchange follows explicit serialization contracts.
- Scheduling and data placement remain separate from the common semantic model.

### 9.2 AI Agent Integration

Scope:

- Function and Servlet discovery.
- TypeInfo-aware argument construction.
- Typed expression composition.
- Compiler-assisted validation.
- Runtime execution.
- Result interpretation and feedback integration.

Acceptance criteria:

- An Agent can discover available functions through defined interfaces.
- Function metadata provides sufficient information to construct valid typed expressions.
- Compiler validation can reject invalid expressions.
- Runtime executes valid expressions through registered Function Instances.
- Agent planning, context management, and decision-making remain outside the core Shark Runtime.

## 4. Cross-Phase Engineering Requirements

The following requirements apply throughout the roadmap.

### 4.1 Compatibility

Every phase must consider the impact on existing schemas, generated code, serialized data, and public interfaces.

Breaking changes require explicit justification and migration guidance.

### 4.2 Test Coverage

Each new contract must have focused unit tests.

Changes crossing subsystem boundaries must include integration tests.

Performance-sensitive components should have repeatable benchmarks.

### 4.3 Documentation

Documentation must evolve alongside implementation.

Changes to shared contracts require corresponding updates to:

- Architecture.
- Type System.
- Data Model.
- Function Model.
- Compiler.
- Runtime.
- Serialization.
- Implementation guidance.

### 4.4 Generated Artifacts

Generated artifacts must be reproducible from their declared inputs.

Generation behavior should be tested independently of incidental source ordering or local build state.

### 4.5 Platform Independence

Core semantic contracts should not depend on a single operating system, compiler, hardware backend, or language runtime.

Platform-specific implementations should be isolated behind appropriate interfaces.

## 5. Parallel Development Opportunities

Some work can proceed concurrently after the relevant contracts are established.

| Workstream | Prerequisite | Can proceed alongside |
|---|---|---|
| Schema Compilation | TypeInfo contract | Data Model implementation |
| Serializer consolidation | TypeInfo and data access contracts | Typed IR development |
| Runtime data access | Data Model contract | Compiler improvements |
| Function Registry | Function Model contract | Serialization work |
| C++ backend | Typed IR contract | Runtime foundations |
| Array execution | Array and Function contracts | External integration preparation |

Parallel development must not create competing definitions of shared contracts.

Where multiple workstreams depend on an unsettled interface, that interface must be resolved first.

## 6. Release and Milestone Definition

Roadmap phases are architectural milestones, not automatic software releases.

A release should be based on a coherent set of capabilities that can be consumed and verified.

A release candidate should satisfy the following conditions:

- Public interfaces are documented.
- Required workflows are implemented.
- Automated tests pass.
- Compatibility behavior is understood.
- Generated artifacts are reproducible.
- Known limitations are documented.
- Integration examples are usable.

The completion of a phase does not imply that every possible implementation or optimization has been completed.

## 7. Long-Term Direction

After the foundational Data & Compute capabilities are established, Shark can expand in several directions:

- More physical data representations and Array encodings.
- Additional vectorized and hardware-specific function implementations.
- Richer expression transformations.
- Deeper integration with SQL and data processing systems.
- Tensor and multimodal execution capabilities.
- Distributed function discovery and execution.
- Agent-oriented typed computation interfaces.

These are expansion directions rather than prerequisites for the initial cohesive implementation.

## 8. Roadmap Summary

The roadmap follows a dependency-driven progression:

1. Stabilize the shared semantic model.
2. Consolidate Schema Compilation.
3. Establish Typed IR.
4. Consolidate Type-driven Serialization.
5. Complete the foundational Runtime.
6. Introduce Array-oriented execution.
7. Establish integrated end-to-end workflows.
8. Build application integrations.
9. Extend into distributed and Agent-oriented capabilities.

The central objective is to establish one reusable semantic foundation before expanding into multiple application domains.

**One unified Data & Compute Model. Multiple execution strategies. Multiple application domains.**

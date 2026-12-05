# Shark Implementation Guide

## 1. Overview

This document defines the engineering principles, implementation boundaries, and development practices for the Shark project.

It translates the architectural model into practical implementation guidance.

Shark is developed as a collection of cooperating components built around a shared Data & Compute Model.

Implementation must preserve the separation between:

- Logical type semantics.
- Runtime data representations.
- Physical data layouts.
- Function semantics.
- Function implementations.
- Compilation and execution.
- Serialization and transport.

The objective is to build a consistent foundation that can evolve without coupling the entire system to one programming language, execution strategy, or application domain.

This document describes implementation direction and engineering constraints. It does not imply that every architectural component is already complete.

## 2. Implementation Principles

### 2.1 Model First

The shared semantic model must be established before building higher-level capabilities on top of it.

TypeInfo, Data Model, and Function Model are foundational dependencies.

Compiler, Runtime, Serialization, and application integrations should reuse these definitions rather than introducing independent representations.

### 2.2 Explicit Module Boundaries

Each subsystem should have a clearly defined responsibility.

A module should depend on the public contracts of another module rather than its internal implementation details.

Changes to one subsystem should not unnecessarily propagate into unrelated subsystems.

### 2.3 Semantic Consistency

The same logical type or function must have consistent semantics across:

- Compiler.
- Typed IR.
- Runtime.
- Serialization.
- Distributed execution.
- External integrations.

Different physical representations and implementations are acceptable as long as they preserve the shared semantic contract.

### 2.4 Separate Metadata from Execution Resources

TypeInfo and Function TypeInfo describe logical definitions.

Runtime objects, memory buffers, function pointers, library handles, and device contexts are implementation resources.

These categories must not be mixed.

Portable metadata should not depend on process-local resources.

### 2.5 Avoid Premature Generalization

Implementation should follow concrete requirements from the architecture.

Do not introduce complex abstractions, execution engines, or optimization frameworks before their responsibilities and interfaces are clear.

Prefer small, composable components with explicit contracts.

### 2.6 Testable Contracts

Public behavior and module boundaries should be verifiable through tests.

Tests should validate semantic correctness independently of implementation-specific optimizations.

## 3. Current Implementation Foundation

Shark has an existing compiler and runtime foundation. Development should extend these capabilities rather than assume that the project is starting from an empty repository.

The following summarizes the implementation status established by the current project context. It is not a substitute for a fresh repository audit.

### 3.1 Compiler Foundation

The compiler already has foundational implementations for:

- Lexer.
- Parser.
- AST.
- Symbol management.
- Type binding.
- Generic type support.
- Constraint-related syntax and semantic structures.
- Annotation processing.
- Schema Pool.
- C++ code generation.

The compiler is primarily implemented in Go.

The existing implementation provides a foundation for completing the schema compilation workflow and developing Typed IR.

### 3.2 Type System Foundation

The compiler has foundational type descriptions and binding mechanisms.

Further work must ensure that compiler-internal type structures and externally consumable TypeInfo have a clear boundary.

The target is a stable semantic type model that can be shared by Compiler, Runtime, Serialization, and other systems.

### 3.3 Runtime Foundation

The C++ Runtime has foundational infrastructure.

However, the complete execution model described in the architecture documents is not yet established.

In particular, the following should not be assumed to be complete:

- A mature runtime TypeInfo lifecycle.
- A complete Data Runtime for Value, Row, and Array.
- A complete Function Registry.
- Function Instance discovery and dispatch.
- A mature vectorized execution infrastructure.
- A complete distributed execution model.

These capabilities require explicit implementation and verification.

### 3.4 Serialization Foundation

Shark has foundational serialization implementations covering:

- Wire.
- JSON.
- TOML.
- Text-oriented serialization.

Generated objects currently provide serialization-related interfaces, including serialization, deserialization, and field-level deserialization.

The encoding implementation is handled by Serializer components, while some field traversal and dispatch responsibilities remain in generated objects.

The longer-term direction is to make Serializer the active owner of format-specific processing, with generated objects and runtime data representations providing metadata and data access.

This is an architectural direction, not a claim that the transition is complete.

### 3.5 Servlet Foundation

Servlet-related foundations exist in the project.

The complete function organization, registration, discovery, and execution lifecycle still needs to be established.

Servlet must retain its defined role as a grouping mechanism for related functions and operators.

### 3.6 Service and Integration

Service functionality has not yet formed a complete implementation.

External application integrations and higher-level execution systems should be treated as subsequent development areas.

## 4. Component Implementation Boundaries

### 4.1 Type System

The Type System owns the shared logical type definitions.

Its implementation responsibilities include:

- Type identity.
- Type categories.
- Logical type semantics.
- Type relationships.
- Structured type metadata.
- Generic type information.
- Type constraints and related metadata.

TypeInfo must remain independent of a specific generated language representation or runtime memory layout.

The Type System must not become a container for arbitrary execution state.

### 4.2 Data Model

The Data Model defines the logical representations of Value, Row, and Array.

Implementation responsibilities include:

- Data access contracts.
- Type association.
- Structured field access.
- Element access.
- Representation-specific metadata.
- Data lifecycle integration.

The implementation must not assume that Row is a collection of independently allocated Value objects.

Likewise, Array must not be implemented as a collection of Value objects.

Physical layouts and encoding strategies should be introduced as separate implementation concerns.

### 4.3 Function Model

The Function Model defines Function TypeInfo, Function Instance, Predicate, and Servlet relationships.

Implementation responsibilities include:

- Function identity.
- Function signatures.
- Parameter and return type references.
- Applicability constraints.
- Instance association.
- Function grouping metadata.

A Function Instance must be associated with an existing Function TypeInfo.

Different implementations must not introduce conflicting logical definitions.

### 4.4 Compiler

The Compiler owns source-language processing and semantic compilation.

Its implementation responsibilities include:

- Lexical analysis.
- Parsing.
- AST construction.
- Symbol resolution.
- Type binding.
- Constraint evaluation.
- Semantic validation.
- Schema artifact generation.
- Typed IR generation.
- IR transformations.
- Backend code generation.

Compiler implementation details must not leak into the Runtime's logical data and function contracts.

### 4.5 Runtime

Runtime owns execution.

Its implementation responsibilities include:

- Runtime type interpretation.
- Runtime data access.
- Function Instance registration.
- Function discovery.
- Applicability checks.
- Implementation selection.
- Expression execution.
- Resource management.

Runtime must not redefine the semantics established by TypeInfo and Function TypeInfo.

### 4.6 Serialization

Serialization owns format-specific encoding and decoding.

Its implementation responsibilities include:

- Type-driven traversal.
- Value encoding.
- Row encoding.
- Array encoding.
- Nested data processing.
- Format validation.
- Schema compatibility.
- Deserialization.

Generated code should provide efficient access to data and metadata where needed.

It should not become the primary owner of every serialization algorithm.

## 5. Compiler Implementation Strategy

### 5.1 Complete the Semantic Foundation

The compiler should first establish consistent semantic representations for declarations and references.

The primary focus is to ensure that:

- AST structures represent source syntax accurately.
- Symbol resolution establishes valid references.
- Type binding resolves types consistently.
- Generic parameters are bound correctly.
- Predicates are evaluated against the intended type information.
- Semantic errors are reported at the correct source locations.

### 5.2 Establish TypeInfo Boundaries

Compiler-internal structures and shared TypeInfo should have explicit responsibilities.

Compiler-internal representations may contain source locations, symbol references, temporary binding information, and other compilation-specific state.

These details should not automatically become part of portable TypeInfo.

TypeInfo should contain the semantic information required by downstream consumers.

### 5.3 Complete Schema Compilation

Schema Compilation should establish a stable workflow for producing semantic metadata.

The implementation should account for:

- Declaration collection.
- Symbol resolution.
- Dependency analysis.
- Type binding.
- Function definition binding.
- Semantic validation.
- Metadata construction.
- Backend generation.

Dependency ordering must be based on actual semantic dependencies rather than simply following source declaration order.

### 5.4 Develop Typed IR

Typed IR should be developed as a distinct compiler representation.

It should:

- Represent resolved computational operations.
- Reference shared TypeInfo.
- Reference Function TypeInfo.
- Preserve expression dependencies.
- Support validation and transformation.
- Remain independent of local Function Instances.

The initial implementation should focus on the semantic requirements of the supported expression model.

A complete SSA-based compiler or LLVM integration is not a prerequisite for establishing Typed IR.

### 5.5 Establish IR Pass Infrastructure

Once the core IR representation is stable, introduce a Pass Manager and structured transformations.

Start with passes that have clear semantic requirements.

Examples include:

- IR validation.
- Type consistency checking.
- Constant evaluation.
- Expression simplification.
- Lowering preparation.

Avoid building a large optimization framework before there are concrete consumers and validated transformation requirements.

### 5.6 Develop Backends Incrementally

The C++ backend is the primary initial target.

Backend implementation should reuse the common semantic model.

Generated code should be treated as a target representation rather than the authoritative definition of Shark semantics.

Additional backends should be introduced when there is a concrete integration requirement.

## 6. Runtime Implementation Strategy

### 6.1 Establish Runtime Type Access

Runtime needs a stable mechanism for accessing TypeInfo.

This is the foundation for data interpretation, function dispatch, and serialization integration.

Runtime type access should not require the compiler's entire internal object graph.

### 6.2 Establish Data Runtime

Implement Value, Row, and Array according to the common Data Model.

The implementation should distinguish:

- Logical data representation.
- Physical storage.
- Data access.
- Lifecycle management.

Array deserves particular attention because it is the foundation for batch-oriented computation.

### 6.3 Establish Function Runtime

Function Runtime should provide a clear lifecycle for:

- Function TypeInfo lookup.
- Function Instance registration.
- Instance discovery.
- Applicability evaluation.
- Implementation selection.
- Invocation.

Registration must validate the relationship between an Instance and its logical function definition.

### 6.4 Introduce Execution Forms

Runtime should support scalar execution and Array-oriented execution.

Array-oriented implementations should be preferred when applicable.

Scalar fallback can provide a general execution path for functions that do not yet have batch-oriented implementations.

The fallback should operate directly on Array data rather than materializing large collections of independently allocated Value objects.

### 6.5 Introduce Expression Execution

After the function and data runtime foundations are stable, introduce Typed IR execution.

The initial implementation can focus on a limited set of expression operations and function invocation.

Execution complexity should grow according to actual requirements.

### 6.6 Resource Management

Resource management should be developed in conjunction with concrete execution requirements.

Avoid prematurely committing to a particular allocator, thread pool, device abstraction, or asynchronous execution framework.

Those mechanisms should be introduced behind explicit execution contracts.

## 7. Serialization Implementation Strategy

### 7.1 Consolidate Serializer Responsibilities

Serialization should progressively move toward a Serializer-driven architecture.

The Serializer owns format-specific encoding and decoding.

Data objects provide access to their contents.

TypeInfo provides logical type information.

Generated code may provide efficient access mechanisms.

### 7.2 Preserve Existing Format Behavior

Existing Wire, JSON, TOML, and text serialization behavior should be treated as compatibility requirements unless an intentional format change is specified.

Changes to internal implementation should not silently alter external serialized representations.

### 7.3 Separate Traversal from Encoding

The implementation should distinguish:

- Type traversal.
- Data access.
- Format-specific encoding.
- Output buffer management.

This separation allows different serialization formats to reuse the same logical data model.

### 7.4 Add Array Support

Array serialization should support batch-oriented processing.

It should avoid unnecessary per-element object creation.

Physical Array encodings and external serialized formats should remain separate concepts.

### 7.5 Define Compatibility Rules

Each serialization format should explicitly define its compatibility behavior.

This includes schema evolution, field identity, missing fields, unknown fields, and type compatibility.

Compatibility rules should be tested independently of generated language object layouts.

## 8. Integration Strategy

### 8.1 Build on Stable Contracts

External systems should integrate through stable TypeInfo, Data Model, Function Model, and Serialization contracts.

They should not depend on compiler-internal AST structures or Runtime implementation details unless explicitly required.

### 8.2 Traditional Programming Integration

Prioritize stable schema generation, data access, and serialization interfaces.

These provide immediate value without requiring the complete execution infrastructure.

### 8.3 Data Processing Integration

Introduce Array and Function Runtime capabilities before building deeper integration with data processing engines.

SQL-specific semantics should remain in the SQL integration layer.

### 8.4 AI Computing Integration

Establish the necessary Tensor TypeInfo and Array execution capabilities before introducing specialized AI execution integrations.

Device-specific behavior should remain in the appropriate backend and Runtime layers.

### 8.5 AI Agent Integration

Agent integration should build on stable function discovery and typed expression interfaces.

It should not become a substitute for completing the underlying Function Model and Runtime.

## 9. Testing Strategy

Testing should validate both semantic contracts and concrete implementations.

### 9.1 Compiler Tests

Compiler tests should cover:

- Lexical analysis.
- Parsing.
- AST construction.
- Symbol resolution.
- Type binding.
- Generic instantiation.
- Predicate evaluation.
- Semantic validation.
- Dependency resolution.
- Typed IR generation.
- Backend output.

### 9.2 Type System Tests

Type System tests should cover:

- Type identity.
- Type category.
- Logical type semantics.
- Type relationships.
- Structured types.
- Generic type behavior.
- Constraint evaluation.

### 9.3 Data Model Tests

Data Model tests should cover:

- Value access.
- Row field access.
- Array element access.
- Type association.
- Nested data.
- Data lifecycle behavior.
- Physical representation correctness.

### 9.4 Function Runtime Tests

Function Runtime tests should cover:

- Function definition lookup.
- Instance registration.
- Invalid registration.
- Multiple Instances for one function.
- Applicability checks.
- Instance selection.
- Scalar execution.
- Array execution.
- Scalar fallback.

### 9.5 Serialization Tests

Serialization tests should cover:

- Primitive values.
- Structured records.
- Nested structures.
- Arrays.
- Binary formats.
- Text formats.
- Round-trip behavior.
- Compatibility behavior.
- Invalid input handling.

### 9.6 Integration Tests

Integration tests should validate complete workflows across subsystem boundaries.

Examples include:

- Schema compilation followed by serialization.
- TypeInfo lookup followed by runtime data access.
- Typed IR execution through Function Runtime.
- Array processing through multiple Function Instances.
- Data exchange between independent runtime processes.

### 9.7 Test Independence

Tests should distinguish semantic correctness from implementation optimization.

For example, scalar and SIMD implementations of the same logical function should be tested against the same semantic expectations.

Performance tests should not replace correctness tests.

## 10. Compatibility and Evolution

Shark is intended to support long-term use across different systems.

Implementation changes must account for the stability of shared contracts.

### 10.1 Type Evolution

Changes to TypeInfo must consider type identity and compatibility with existing schemas and serialized data.

A physical layout optimization should not automatically imply a change in logical type identity.

### 10.2 Function Evolution

Function TypeInfo changes must preserve or explicitly revise function semantics.

Adding a new Function Instance should not require changing the logical function definition when the semantics remain unchanged.

### 10.3 Serialization Evolution

External serialized formats require explicit compatibility rules.

Internal implementation changes must not silently break existing wire contracts.

### 10.4 IR Evolution

Typed IR should have clearly defined semantic invariants.

IR changes must preserve the ability to validate and interpret logical expressions consistently.

### 10.5 Generated Code Evolution

Generated language representations may evolve independently of the underlying logical type definitions, subject to documented source and binary compatibility requirements.

## 11. Implementation Workflow

Development should proceed through small, verifiable increments.

A typical implementation workflow is:

1. Identify the architectural responsibility.
2. Define the semantic contract.
3. Identify dependencies and module boundaries.
4. Design the minimum necessary implementation.
5. Implement the behavior.
6. Add focused unit tests.
7. Add integration tests where subsystem boundaries are involved.
8. Verify compatibility.
9. Update the corresponding documentation.

A change should not introduce new semantic responsibilities into an unrelated subsystem merely because it is convenient for the current implementation.

### 11.1 Design Before Implementation

For changes that affect shared contracts, establish the design before modifying dependent modules.

This is particularly important for:

- TypeInfo.
- Data representations.
- Function TypeInfo.
- Typed IR.
- Serialization formats.
- Runtime interfaces.

### 11.2 Keep Changes Focused

Prefer changes that implement one coherent capability.

Avoid combining unrelated architecture changes, refactoring, and new features in a single implementation step.

### 11.3 Verify at Module Boundaries

When changing a shared contract, verify all affected consumers.

A compiler change may affect generated code, Runtime, and Serialization.

A TypeInfo change may affect every subsystem that interprets types.

### 11.4 Documentation as an Engineering Artifact

Documentation should describe actual contracts and behavior.

When implementation diverges from the design, either correct the implementation or explicitly revise the design.

Do not silently treat an incomplete implementation as if the target architecture had already been achieved.

## 12. Implementation Priorities

The recommended engineering dependency order is:

1. Stabilize TypeInfo and its semantic boundaries.
2. Complete the Data Model contracts.
3. Complete Function TypeInfo and Function Instance contracts.
4. Consolidate Schema Compilation.
5. Establish Typed IR.
6. Consolidate Serializer-driven processing.
7. Complete the foundational Runtime.
8. Implement function registration and dispatch.
9. Introduce Array-oriented execution.
10. Integrate higher-level application systems.

This order expresses architectural dependencies, not a requirement that every item be implemented strictly sequentially.

Independent work can proceed in parallel when its interfaces are stable.

## 13. Engineering Constraints

The following constraints should guide implementation decisions.

### 13.1 Do Not Mix Semantic and Physical Types

Logical type identity must remain separate from physical representation.

### 13.2 Do Not Make Generated Objects the Entire Runtime

Generated objects are useful language representations and data access mechanisms.

They should not become the only representation of types, data, functions, and serialization behavior.

### 13.3 Do Not Bind IR to Local Implementations

Typed IR should reference logical function definitions rather than local function pointers or device resources.

### 13.4 Do Not Turn Servlet into an Execution Engine

Servlet organizes related functions and operators.

Function Runtime and Compute Runtime own registration, dispatch, and execution.

### 13.5 Do Not Confuse Array with a Container of Value Objects

Array is a fundamental batch-oriented data representation.

Its implementation should support efficient access and processing without requiring one independently allocated Value object per element.

### 13.6 Do Not Couple Serialization to One Generated Language

Serialization should operate through TypeInfo and data access contracts.

Generated language representations are implementation details.

### 13.7 Do Not Prematurely Build a Complete General-Purpose Compiler Backend

Typed IR and its transformation infrastructure should evolve according to actual requirements.

A full LLVM or MLIR-based execution architecture is not a prerequisite for the initial Shark implementation.

## 14. Summary

Shark implementation should proceed from stable semantic contracts toward reusable execution capabilities.

The Type System, Data Model, and Function Model establish the shared foundation.

Compiler produces semantic artifacts and typed expressions.

Serialization provides typed data exchange.

Runtime connects logical operations with concrete implementations.

Higher-level integrations reuse these capabilities without redefining their semantics.

The central engineering principle is:

**Establish stable contracts first, implement independent components around those contracts, and expand execution capabilities incrementally.**

# Shark Function Model

## 1. Overview

Shark defines a unified Function Model for describing, organizing, discovering, and executing computational operations.

The Function Model separates the semantic definition of a function from its concrete implementation.

It consists of four primary concepts:

- **Function TypeInfo**: Defines the identity, signature, and semantic contract of a function.
- **Function Instance**: Provides a concrete implementation of a function.
- **Predicate**: Defines type constraints and conditions for function applicability.
- **Servlet**: Organizes related functions and operators into functional groups.

These concepts work with the shared Shark TypeInfo system and Data Model.

The Function Model provides a common foundation for scalar programming, vectorized computation, data processing, AI computing, multimodal operations, and AI Agent function discovery.

## 2. Design Principles

### 2.1 Separate Function Semantics from Implementation

A function's semantic identity must not depend on a particular implementation.

The same logical function may have multiple implementations optimized for different execution environments.

For example, an addition function may have scalar, vectorized, SIMD, and device-specific implementations.

These implementations share the same function semantics.

### 2.2 Type-Driven Function Definitions

Function signatures are defined using Shark TypeInfo.

Parameter types and return types must refer to the shared type system rather than introducing function-specific type definitions.

This allows functions to be understood consistently across compilers, runtimes, and external systems.

### 2.3 Explicit Applicability Constraints

Function applicability may depend on more than exact type identity.

Predicate provides a mechanism for expressing constraints over parameter types and other relevant type properties.

This supports generic functions and type-aware implementation selection.

### 2.4 Implementation Independence

Function implementations may differ in programming language, execution strategy, hardware target, and runtime environment.

These differences must not change the logical identity of the function.

### 2.5 Composable Capabilities

Functions are the fundamental units of computation.

They can be exposed individually and organized into Servlets for discovery and use by applications, programming environments, and AI Agents.

## 3. Function TypeInfo

### 3.1 Definition

Function TypeInfo describes the semantic identity and contract of a function.

It defines what an operation means and how it can be invoked at the logical level.

A Function TypeInfo includes the semantic information necessary to describe:

- Function identity.
- Parameter definitions.
- Parameter types.
- Return type information.
- Type constraints.
- Other function-specific semantic metadata.

Function TypeInfo is metadata, not executable code.

It does not contain a particular implementation or depend on a specific execution engine.

### 3.2 Function Identity

A function needs an identity independent of its concrete implementation.

Its identity must not be confused with:

- A source-language function name.
- A C++ function pointer.
- A dynamic library symbol.
- A runtime registration handle.
- A particular SIMD or GPU implementation.

Names are useful for discovery and source-level references, but function identity must be based on the semantic definition rather than implementation details.

### 3.3 Function Signature

A function signature describes its logical input and output types.

For example:

```text
ADD(INT32, INT32) -> INT32
```

This describes an addition operation over two INT32 values.

The signature establishes the logical contract.

It does not specify whether the operation is implemented through scalar instructions, SIMD instructions, vectorized processing, or a device-specific execution mechanism.

### 3.4 Function Semantics

Function TypeInfo represents more than a callable address.

It describes the meaning and contract of an operation.

Implementations registered under the same Function TypeInfo must conform to that contract.

Differences in execution strategy are implementation differences, not changes in function semantics.

## 4. Function Instance

### 4.1 Definition

Function Instance represents a concrete implementation of a Function TypeInfo.

It provides the executable implementation associated with a logical function definition.

An Instance may be implemented using:

- Native language functions.
- Scalar execution.
- Vectorized execution.
- SIMD instructions.
- Hardware-specific operations.
- Other runtime-supported execution mechanisms.

Function Instance is implementation-specific and may depend on local runtime resources.

### 4.2 Registration

A Function Instance must be associated with an existing Function TypeInfo.

A function implementation cannot independently introduce a new function identity by registering an Instance without a corresponding semantic definition.

This ensures that executable capabilities remain connected to explicit and discoverable function contracts.

### 4.3 Multiple Implementations

One Function TypeInfo may have multiple Function Instances.

For example:

```text
Function TypeInfo:
    ADD(INT32, INT32) -> INT32

Function Instances:
    Scalar
    Vectorized
    SIMD
    AVX2
    AVX-512
    GPU
```

These are different implementations of the same logical operation.

They do not represent different function semantics.

Adding an optimized implementation must not require introducing a new Function TypeInfo.

### 4.4 Implementation Capabilities

Different Instances may have different execution capabilities and requirements.

These may include:

- Supported input representations.
- Supported physical layouts.
- Execution form.
- Hardware requirements.
- Runtime dependencies.
- Implementation-specific constraints.

Runtime uses this information when determining whether an Instance is suitable for a particular execution context.

The exact capability and registration metadata are implementation-level concerns.

## 5. Function Dispatch

Function Dispatch selects an appropriate Function Instance for a logical function invocation.

The dispatch process connects the semantic function definition with an available implementation.

### 5.1 Dispatch Inputs

Dispatch may consider:

- Function TypeInfo.
- Actual input TypeInfo.
- Predicate constraints.
- Input data representation.
- Available Function Instances.
- Execution environment.
- Implementation capabilities.

The logical function definition remains unchanged throughout this process.

### 5.2 Implementation Selection

Multiple Instances may be valid for the same function invocation.

Runtime selects an implementation according to applicability and execution requirements.

For example, an addition operation may use:

- Scalar execution for individual values.
- Vectorized execution for Array inputs.
- SIMD execution when supported by the data layout and hardware.
- A device-specific implementation when the execution environment supports it.

The selected Instance is an execution decision, not a change in function identity.

### 5.3 Scalar and Array Execution

Shark distinguishes scalar and batch-oriented computation.

A function may provide a scalar implementation operating on individual Values and an Array-oriented implementation operating on batches.

For Array inputs, Runtime should prefer a suitable Array-oriented implementation when one is available.

If no suitable Array-oriented implementation exists, Runtime may use a scalar implementation to process elements and write the results into an output Array.

Scalar execution provides a fundamental execution capability. Vectorized and hardware-specific implementations provide optimization opportunities.

The precise mapping between logical function signatures and different execution forms is an execution-model concern.

### 5.4 Dispatch Independence

Dispatch must not redefine function semantics.

A different Instance may be selected according to the execution environment while preserving the same logical operation.

This allows implementation optimization and hardware adaptation without changing application-level function references.

## 6. Predicate and Function Constraints

### 6.1 Definition

Predicate provides a composable mechanism for expressing conditions over types.

Within the Function Model, Predicate describes the type constraints under which a function or implementation is applicable.

It works with the shared Shark TypeInfo system.

### 6.2 Function Applicability

A function may accept a category of types rather than one fixed type.

For example:

```text
T[is_integer]
```

This expresses a constraint requiring T to satisfy the integer predicate.

More complex constraints can be composed:

```text
(is_integer or is_string) and not is_void
```

These constraints can be used to describe generic function applicability.

### 6.3 Predicate and Generic Functions

Predicate allows a function definition to express constraints over generic parameters.

The function contract can therefore describe a family of valid type combinations without requiring a separate semantic definition for every concrete type combination.

### 6.4 Predicate and Instance Selection

Predicate can also participate in determining whether a Function Instance is applicable.

The distinction is important:

- Function TypeInfo defines the logical function contract.
- Function constraints define the types accepted by that contract.
- Instance capabilities describe the types and execution conditions supported by a particular implementation.
- Dispatch selects an applicable implementation.

These responsibilities must remain separate.

## 7. Servlet

### 7.1 Definition

Servlet is a grouping mechanism for related functions and operators.

A Servlet contains a collection of computational capabilities organized around a functional category.

It is not itself a function implementation or a replacement for Function TypeInfo.

Individual functions retain their own semantic identities and implementations.

### 7.2 Function Organization

Servlet organizes related operations into discoverable groups.

For example:

**JSON Servlet**

- JSON parsing.
- JSON field extraction.
- JSON value access.
- JSON modification.
- JSON serialization.

**Aggregate Servlet**

- SUM.
- AVG.
- MIN.
- MAX.
- COUNT.

**Image Servlet**

- Image decoding.
- Resizing.
- Cropping.
- Image encoding.

**Audio Servlet**

- Audio decoding.
- Resampling.
- Transcription.
- Audio transformation.

These examples illustrate functional grouping. They do not prescribe a fixed built-in Servlet catalog.

### 7.3 Servlet and Function

Servlet organizes functions but does not redefine their semantics.

Each function belongs to the common Function Model and has its own Function TypeInfo and associated Instances.

The same function may be exposed through different application contexts without requiring its semantic identity to change.

### 7.4 Servlet and Runtime

Runtime provides the mechanisms for registering, discovering, and invoking the functions exposed through Servlets.

Servlet provides the organizational structure.

Function TypeInfo defines the operation.

Function Instance provides its implementation.

Runtime manages execution.

### 7.5 Servlet and AI Agents

Servlet provides a useful organizational structure for exposing computational capabilities to AI Agents.

An Agent can discover a group of related operations and inspect the corresponding function descriptions.

Function TypeInfo provides structured information about each operation's inputs, outputs, and constraints.

The Agent can use this information to select and compose functions.

Servlet does not itself perform planning or decision-making. Those responsibilities remain with the Agent.

## 8. Function Model and Data Model

The Function Model uses the common Data Model for function inputs and outputs.

Function signatures refer to Shark TypeInfo.

Implementations operate on the corresponding data representations.

The relationship is:

```text
             Function TypeInfo
                    |
             Parameter Types
                    |
             Return Type
                    |
             Function Instance
                    |
           Value / Row / Array
                    |
                 Runtime
```

The actual execution form depends on the function contract and available implementations.

### 8.1 Value

Value provides the data abstraction for individual scalar operations.

### 8.2 Row

Row provides the data abstraction for structured record operations.

### 8.3 Array

Array provides the data abstraction for batch-oriented operations.

Array-oriented implementations can process multiple values through one function invocation rather than requiring independent object-level calls for every element.

## 9. Function Model and Runtime

Runtime is responsible for making function definitions executable.

Its responsibilities include:

- Maintaining access to Function TypeInfo.
- Registering Function Instances.
- Discovering available implementations.
- Evaluating applicability constraints.
- Selecting suitable implementations.
- Invoking implementations.
- Managing execution resources.

Function TypeInfo and Function Instance must remain distinguishable throughout the Runtime.

The Runtime should not make implementation-specific details part of the logical function definition.

## 10. Function Model and IR

IR represents logical function invocations through references to Function TypeInfo.

An IR function call describes which logical operation is being performed and the associated typed arguments.

It should not directly bind to a particular Function Instance during ordinary logical expression construction.

This preserves implementation independence.

The Runtime or a later execution-planning stage can select the actual Instance according to available capabilities and execution conditions.

The relationship can be summarized as:

```text
Source Expression
       |
       v
Typed IR
       |
       v
Function TypeInfo
       |
       v
Runtime Dispatch
       |
       v
Function Instance
       |
       v
Execution
```

This separation allows the same logical expression to execute through different implementations.

## 11. Distributed Execution

The Function Model provides a foundation for function execution across distributed environments.

Distributed components need to agree on function semantics, while their available implementations may differ.

### 11.1 Shared Function Semantics

A Function TypeInfo provides the logical function contract.

Different nodes can understand the same function definition independently of their local implementation.

### 11.2 Local Implementations

Each node may register different Function Instances according to its available software and hardware capabilities.

One node may provide a SIMD implementation while another provides only scalar execution.

These differences do not change the logical function identity.

### 11.3 Implementation Portability

Function TypeInfo is suitable for describing and referencing logical operations across nodes.

A concrete Function Instance may contain local function pointers, library handles, device contexts, or other environment-specific resources.

Such implementation details should not be confused with portable function metadata.

### 11.4 Distributed Applicability

A distributed execution system must determine whether a node can execute a required function.

This requires checking the availability of a compatible Function Instance and its execution requirements.

Function semantics and implementation availability remain separate concerns.

## 12. Function Model and AI Agents

The Function Model provides structured computational capabilities that AI Agents can discover and invoke.

### 12.1 Function Discovery

Agents can discover functions exposed through Servlets.

This provides a way to organize available operations by functional category.

### 12.2 Semantic Understanding

Function TypeInfo provides machine-readable information about:

- Function identity.
- Input types.
- Output types.
- Constraints.
- Semantic metadata.

This allows Agents to reason about operations using structured contracts rather than relying exclusively on natural-language tool descriptions.

### 12.3 Function Composition

Agents can compose multiple functions into computational expressions.

TypeInfo and Predicate provide information for validating compatibility between connected operations.

### 12.4 Execution

Once an expression has been constructed and validated, it can be submitted to the Shark execution infrastructure.

Runtime resolves logical function references to available implementations.

The Agent is responsible for task planning and composition. Shark provides the underlying function semantics and execution capabilities.

## 13. Design Requirements

The Function Model should satisfy the following requirements.

### 13.1 Semantic Identity

Every function must have an explicit semantic identity independent of its implementation.

### 13.2 Shared Type System

Function signatures must use the common Shark TypeInfo system.

### 13.3 Implementation Separation

One Function TypeInfo may have multiple Function Instances.

### 13.4 Explicit Constraints

Function applicability must be expressible through the Predicate mechanism.

### 13.5 Runtime Dispatch

Runtime must be able to select suitable implementations without changing logical function semantics.

### 13.6 Data Model Integration

Functions must work with the common Value, Row, and Array data representations.

### 13.7 Servlet Organization

Related functions must be organizable and discoverable through Servlets.

### 13.8 Distributed Compatibility

Logical function definitions must be distinguishable from environment-specific implementation resources.

### 13.9 Agent Accessibility

Function descriptions must provide sufficient structured information for discovery, validation, and composition by external applications and AI Agents.

## 14. Summary

Shark separates computational semantics, implementation, constraints, and functional organization.

- Function TypeInfo defines what a function is.
- Function Instance defines how a function is implemented.
- Predicate defines the type conditions under which a function is applicable.
- Servlet organizes related functions and operators.
- Runtime discovers, selects, and executes implementations.

The same logical function can have multiple implementations without changing its semantic identity.

The central principle is:

**One logical function definition, multiple execution implementations, and a common mechanism for discovery and composition.**

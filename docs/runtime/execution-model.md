# Shark Runtime Execution Model

## 1. Overview

Shark Runtime provides the execution foundation for the Shark Data & Compute Model.

It connects logical computational expressions with concrete execution implementations.

The Runtime operates on the shared Shark TypeInfo, Data Model, and Function Model. It is responsible for making typed expressions executable without coupling logical semantics to a particular implementation or execution environment.

Its primary responsibilities include:

- Managing runtime type information.
- Managing runtime data representations.
- Registering and discovering function implementations.
- Resolving logical function invocations.
- Selecting suitable Function Instances.
- Executing scalar and batch-oriented operations.
- Managing execution resources.
- Supporting different execution environments.

The Runtime is not itself a compiler, query optimizer, storage engine, or distributed scheduler. These systems may use the Runtime as their execution foundation.

## 2. Runtime Architecture

The Runtime is organized around several cooperating responsibilities.

### 2.1 Type Runtime

Type Runtime provides runtime access to Shark TypeInfo.

It supports:

- Type identity resolution.
- Type metadata access.
- Type relationship inspection.
- Type compatibility checks.
- Runtime type interpretation.

Type Runtime uses the common type definitions established by the Shark Type System.

It must not introduce a separate, incompatible type system for execution.

### 2.2 Data Runtime

Data Runtime manages the runtime representations of Value, Row, and Array.

It provides the mechanisms required to access and manipulate data according to their associated TypeInfo.

Its responsibilities include:

- Value access.
- Row field access.
- Array element access.
- Data representation interpretation.
- Runtime data lifecycle management.

The logical data model remains independent of a specific physical memory layout.

### 2.3 Function Runtime

Function Runtime manages Function TypeInfo and Function Instances.

Its responsibilities include:

- Function definition lookup.
- Function Instance registration.
- Implementation discovery.
- Applicability evaluation.
- Implementation selection.
- Function invocation.

Function Runtime preserves the separation between function semantics and implementation.

### 2.4 Compute Runtime

Compute Runtime coordinates the execution of computational expressions.

It connects typed expressions, function dispatch, data access, and execution resources.

Its responsibilities include:

- Executing logical expressions.
- Resolving function invocations.
- Coordinating intermediate results.
- Managing execution dependencies.
- Coordinating batch-oriented computation.

### 2.5 Resource Management

Runtime manages resources required by execution.

Depending on the execution environment, these resources may include:

- Memory.
- Temporary data buffers.
- Execution contexts.
- Device resources.
- Function implementation resources.

Resource management is an execution concern and should not become part of logical TypeInfo or Function TypeInfo.

## 3. Runtime Data Representation

Runtime operates on the three fundamental data representations defined by the Shark Data Model.

### 3.1 Value

Value represents an individual logical value.

Runtime provides the mechanisms required to access and process individual values according to their TypeInfo.

A Value is a data abstraction. It does not necessarily require an independently allocated runtime object.

### 3.2 Row

Row represents a structured record described by a Struct TypeInfo.

Runtime interprets the record according to its type metadata and provides access to its fields.

The physical representation of a Row is independent of its logical field definitions.

### 3.3 Array

Array represents a collection of values sharing a common element type.

Runtime uses TypeInfo to interpret the element type and the corresponding data representation.

Array is the primary data representation for batch-oriented execution.

It supports execution over collections without requiring every element to be materialized as an independent Value object.

### 3.4 Type and Layout Separation

Runtime must distinguish:

- Logical type semantics.
- Physical data layout.
- Data encoding.
- Serialization format.

TypeInfo describes logical type information.

Runtime interprets the actual data representation and its physical layout.

Encoding determines how data is physically represented.

Serialization determines how data is transferred or persisted.

These concepts are related but are not interchangeable.

## 4. Function Execution

### 4.1 Logical Invocation

A function invocation identifies a logical operation through Function TypeInfo.

The invocation contains typed input expressions or data references.

It does not need to identify a particular Function Instance at the logical level.

This allows the same expression to execute through different implementations.

### 4.2 Function Resolution

When executing a function invocation, Runtime resolves its Function TypeInfo.

It then discovers the Function Instances associated with that definition.

The resolution process must preserve the distinction between:

- The logical function identity.
- The function's applicability constraints.
- The capabilities of each implementation.
- The current execution environment.

### 4.3 Instance Selection

Runtime selects a suitable Function Instance according to the invocation and execution context.

Selection may consider:

- Input TypeInfo.
- Predicate constraints.
- Input data representation.
- Supported execution form.
- Physical layout requirements.
- Hardware capabilities.
- Available runtime resources.

The selection process must not alter the logical meaning of the function.

### 4.4 Invocation

After selecting an Instance, Runtime invokes its implementation using the required runtime data representation.

The Instance performs the actual computation.

Runtime coordinates the invocation and manages the resources required by the execution.

The exact invocation ABI and calling conventions are implementation-level decisions.

## 5. Scalar and Array Execution

Shark Runtime supports both individual-value execution and batch-oriented execution.

These are execution forms of the common Function Model, not separate function semantic systems.

### 5.1 Scalar Execution

Scalar execution processes individual values.

It provides a fundamental execution form for operations that naturally work on one value or for implementations that do not provide batch-oriented execution.

### 5.2 Array Execution

Array execution processes collections of values.

An Array-oriented Function Instance can operate on batches directly.

This avoids requiring Runtime to construct and manage a large number of independent Value objects for ordinary batch processing.

Array execution provides a foundation for:

- Vectorized computation.
- Columnar processing.
- Batch transformation.
- SIMD optimization.
- Device-oriented computation.

### 5.3 Scalar Fallback

Not every function needs to provide an Array-oriented implementation.

When no suitable Array-oriented Instance is available, Runtime may use a scalar implementation as a fallback.

The general execution process is:

1. Read input elements from the input Arrays.
2. Invoke the scalar implementation for each element.
3. Write each result into the output Array.

The fallback should operate directly on the Array data representation.

It should not require long-lived collections of independently allocated Value objects.

### 5.4 Execution Optimization

Array-oriented implementations should be preferred when they are applicable and available.

A Runtime may choose among different implementations according to execution capabilities and requirements.

For example:

- General scalar implementation.
- Vectorized implementation.
- SIMD implementation.
- Hardware-specific implementation.

These are implementation alternatives for the same logical function.

### 5.5 Execution Semantics

Scalar and Array execution must preserve the logical contract defined by Function TypeInfo.

Optimization must not silently change the function's externally observable semantics.

Specific rules for NULL handling, error propagation, partial results, and element-level failure are part of the detailed function execution contract and must be defined consistently before implementations rely on them.

## 6. Expression Execution

Runtime executes typed computational expressions produced by the compiler or supplied through supported integration interfaces.

### 6.1 Typed Expression

A typed expression contains resolved references to types and logical functions.

Its nodes describe operations and their dependencies.

Runtime interprets these nodes according to their semantics.

### 6.2 Execution Dependencies

Expressions may contain dependencies between operations.

Runtime must respect these dependencies when executing the expression.

Independent operations may be eligible for parallel execution, subject to the execution model and resource constraints.

### 6.3 Intermediate Results

Expression execution may produce intermediate Values, Rows, or Arrays.

Runtime manages these results according to their representation and lifecycle.

Intermediate data management is independent of the logical expression structure.

### 6.4 Execution Strategy

The logical expression should not prescribe every low-level execution decision.

Runtime and higher-level execution planners may determine:

- Evaluation order.
- Batch boundaries.
- Parallel execution.
- Implementation selection.
- Resource allocation.

The execution strategy must preserve the logical semantics of the expression.

## 7. Execution Resources

Runtime is responsible for coordinating the resources required by computation.

### 7.1 Memory

Runtime manages memory used by input data, intermediate results, and output data.

The allocation strategy may vary by execution environment and data representation.

Logical types must not depend on a particular allocator.

### 7.2 Execution Context

An execution context represents the environment in which computation takes place.

It may contain references to resources and execution capabilities needed by Function Instances.

The context is an execution concern rather than part of Function TypeInfo.

### 7.3 Hardware Resources

Runtime may support different hardware environments.

Examples include:

- General-purpose CPUs.
- SIMD-capable CPUs.
- GPUs.
- Other specialized accelerators.

A hardware-specific Function Instance may require corresponding device resources.

The existence of a hardware-specific implementation does not change the logical function definition.

### 7.4 Resource Lifecycle

Runtime must manage resource acquisition, use, and release.

The lifecycle of an implementation-specific resource must remain separate from the lifetime and identity of its Function TypeInfo.

## 8. Runtime Registration and Discovery

Runtime provides the mechanisms for making function implementations available for execution.

### 8.1 Function Registration

A Function Instance is registered against an existing Function TypeInfo.

Registration makes the implementation available for discovery and dispatch.

An implementation must not introduce an unrelated function definition through registration.

### 8.2 Servlet Registration

Servlet organizes related functions and provides a functional grouping mechanism.

Runtime may use Servlet metadata to discover and expose groups of functions.

Servlet organization does not replace individual function registration or identity.

### 8.3 Discovery

Runtime supports discovery of available functions and implementations.

Discovery may be used by:

- Applications.
- Compiler integrations.
- Execution planners.
- SQL engines.
- AI Agents.

Discovery should expose logical function descriptions separately from local implementation details.

### 8.4 Runtime Availability

A function may have a valid Function TypeInfo while no compatible Function Instance is currently available.

This is a valid distinction.

A logical function definition describes a computational capability, while Runtime availability determines whether that capability can be executed in the current environment.

## 9. Distributed Execution

Shark Runtime provides a foundation for execution in distributed environments.

The logical model and local execution resources must remain independent.

### 9.1 Shared Semantics

Distributed nodes can use the same TypeInfo and Function TypeInfo definitions.

This provides a consistent understanding of data and computational operations.

### 9.2 Local Implementations

Each node may have different Function Instances.

Runtime selects implementations available in the local environment.

A node does not need to use the same implementation as another node, provided the implementation conforms to the same logical function contract.

### 9.3 Execution Environment

A distributed execution system may coordinate:

- Data placement.
- Task assignment.
- Function availability.
- Execution resource allocation.
- Intermediate result transfer.

These responsibilities may belong to a higher-level distributed execution system rather than the local Runtime itself.

### 9.4 Portability

Logical expressions should remain independent of local function pointers, library handles, device contexts, and other implementation-specific resources.

This separation enables expressions and function definitions to be understood across different execution environments.

## 10. Runtime and Compiler

The compiler and Runtime have distinct responsibilities.

### 10.1 Compiler Responsibilities

The compiler is responsible for:

- Parsing source definitions and expressions.
- Resolving symbols.
- Binding types.
- Validating semantic constraints.
- Producing typed expressions or other compilation outputs.

### 10.2 Runtime Responsibilities

Runtime is responsible for:

- Interpreting executable expressions.
- Resolving logical function references.
- Selecting Function Instances.
- Managing runtime data.
- Executing operations.
- Managing execution resources.

### 10.3 Typed IR Boundary

Typed IR provides the logical interface between compilation and execution.

It refers to TypeInfo and Function TypeInfo rather than embedding local implementation resources.

This prevents compilation results from being unnecessarily coupled to a particular Runtime instance or hardware environment.

## 11. Runtime and Serialization

Runtime data representations and serialized data formats are separate concerns.

Runtime operates on Value, Row, and Array.

Serialization converts supported data representations into external formats and reconstructs them when needed.

Runtime may use serialization to exchange data with other processes or distributed nodes.

However:

- Runtime data layout is not a serialization format.
- Array encoding is not automatically an external wire format.
- Function Instance resources are not ordinary data fields.
- Logical TypeInfo remains distinct from serialized metadata.

The detailed encoding and serialization rules are defined in the Serialization Model.

## 12. Runtime and Higher-Level Systems

Shark Runtime provides common execution capabilities to higher-level systems.

### 12.1 Traditional Programming

Applications can use Shark types, data representations, and functions through supported language integrations.

Runtime provides execution services without requiring applications to implement every operation independently.

### 12.2 Data Processing

Data processing systems can use Shark's Array model and Function Model as a common computational foundation.

Higher-level systems remain responsible for their own query semantics, relational operators, and optimization strategies.

### 12.3 AI Computing

AI computing systems can use Shark types, arrays, functions, and execution capabilities.

Specialized graph execution, automatic differentiation, model training, and device scheduling remain responsibilities of the corresponding higher-level systems unless explicitly integrated.

### 12.4 Multimodal Computing

Multimodal operations can be provided through functions organized into appropriate Servlets.

The Runtime executes these functions through registered implementations.

A binary value does not automatically gain image, audio, or other domain-specific operations merely because of its contents. Such operations must be explicitly provided through the Function Model.

### 12.5 AI Agents

AI Agents can discover functions and construct typed expressions.

Runtime provides the execution foundation for those expressions.

Agent planning, decision-making, and interaction management remain outside the core Runtime.

## 13. Design Requirements

The Runtime should satisfy the following requirements:

1. Use the shared TypeInfo system rather than introducing an incompatible runtime type system.
2. Support Value, Row, and Array as fundamental data representations.
3. Keep logical data semantics separate from physical memory layout and encoding.
4. Keep Function TypeInfo separate from Function Instance.
5. Support multiple implementations for the same logical function.
6. Support implementation discovery and runtime dispatch.
7. Support scalar and Array-oriented execution.
8. Provide scalar fallback where applicable.
9. Preserve logical function semantics across execution strategies.
10. Manage execution resources independently of logical metadata.
11. Keep typed expressions independent of local implementation handles.
12. Provide an execution foundation that can be integrated into higher-level systems.

## 14. Summary

Shark Runtime connects the logical Data & Compute Model with concrete execution.

Its responsibilities are divided into type interpretation, data management, function management, computation coordination, and resource management.

The central execution path is:

```text
Typed Expression
       |
       v
Function TypeInfo
       |
       v
Function Resolution
       |
       v
Instance Selection
       |
       v
Function Instance
       |
       v
Value / Row / Array Execution
       |
       v
Result
```

The Runtime preserves the distinction between what a computation means and how it is executed.

**One logical execution model, multiple implementation strategies, and a common runtime foundation.**

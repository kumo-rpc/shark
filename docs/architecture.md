# Shark Architecture

## 1. Overview

Shark is designed as a unified Data & Compute Infrastructure.

Its architecture is centered around a common data and computation model that provides consistent type semantics, data representations, function definitions, and execution capabilities across different systems.

Rather than treating schema compilation, data serialization, computation, and runtime execution as independent subsystems, Shark connects them through a shared model.

The overall architecture consists of the following major components:

- **Core Model**: Defines the common types, data representations, and function semantics.
- **Compiler**: Processes Shark schemas and computational expressions, performs semantic analysis, and produces executable representations.
- **IR**: Represents typed logical computation independently of source-language syntax and physical execution.
- **Runtime**: Provides function registration, implementation selection, computation execution, and resource management.
- **Serialization**: Defines how data is encoded, decoded, and exchanged between systems.
- **Integration Layer**: Connects Shark with programming languages, data processing systems, AI frameworks, and external applications.

The Core Model is the architectural foundation. Other components consume and implement its contracts rather than defining independent and incompatible models.

## 2. Architectural Principles

### 2.1 Core Model as the Foundation

The Core Model is the source of shared data and computation semantics.

Types, data representations, and function contracts must have consistent meanings across the Compiler, IR, Runtime, and Serialization subsystems.

No individual subsystem should become the owner of an independent type system that conflicts with the common model.

### 2.2 Separation of Logical Semantics and Physical Execution

Shark separates logical descriptions from their physical implementations.

For example:

- A logical type is distinct from its physical storage representation.
- A function definition is distinct from its concrete implementation.
- A logical expression is distinct from its execution plan.
- An Array is distinct from its physical encoding.
- Serialization is distinct from in-memory data layout.

This separation allows Shark to support different languages, memory layouts, hardware targets, and execution strategies without changing the underlying semantics.

### 2.3 Shared Contracts Across Subsystems

Subsystems communicate through explicit model definitions and contracts.

The Compiler understands TypeInfo and Function TypeInfo.

IR references the same type and function semantics.

Runtime resolves function definitions to available implementations.

Serialization uses type metadata to encode and reconstruct data.

This creates a consistent path from schema definition to data representation and computation execution.

## 3. High-Level Architecture

The architecture can be understood as several cooperating layers.

```text
                 Applications
                       |
        +--------------+--------------+
        |              |              |
   Traditional     Data Systems     AI / Agents
   Programming       SQL / OLAP     AI Computing
        |              |              |
        +--------------+--------------+
                       |
              Integration Layer
                       |
        +--------------+--------------+
        |              |              |
     Compiler         IR         Function Access
        |              |              |
        +--------------+--------------+
                       |
                 Core Model
        +--------------+--------------+
        |              |              |
     TypeInfo      Data Model    Function Model
        |              |              |
        +--------------+--------------+
                       |
                    Runtime
        +--------------+--------------+
        |              |              |
     Function       Data          Execution
     Dispatch     Management      Resources
        |              |              |
        +--------------+--------------+
                       |
                 Serialization
                       |
             External Systems / RPC
```

This diagram describes architectural responsibilities and relationships, not a mandatory runtime call sequence.

The Core Model is shared across the system. Compiler, IR, Runtime, and Serialization are different consumers and implementers of that model.

## 4. Core Model

The Core Model defines the common semantics used throughout Shark.

It consists of three closely related areas.

### 4.1 Type System

The type system is centered around TypeInfo.

TypeInfo provides stable type identity and semantic descriptions independent of programming languages and physical layouts.

It is used by:

- Schema definitions.
- Compiler type binding.
- IR type references.
- Value, Row, and Array.
- Function signatures.
- Serialization.
- Runtime type inspection and dispatch.

Logical types and physical representations remain distinct.

### 4.2 Data Model

Shark provides three fundamental data representations:

- Value
- Row
- Array

They share TypeInfo but have different data organization and access characteristics.

Array provides the foundation for batch-oriented and columnar computation.

Tensor is a type described by TypeInfo and participates in the same data model.

Physical layouts and encodings are separate from these logical data representations.

### 4.3 Function Model

The Function Model separates function semantics from concrete execution implementations.

Its primary concepts are:

- Function TypeInfo
- Function Instance
- Predicate
- Servlet

Function TypeInfo defines the semantic identity and signature of an operation.

Function Instance provides a concrete implementation.

Predicate expresses constraints used for type checking and function matching.

Servlet organizes related functions and operators into discoverable groups.

Together, these concepts provide a common mechanism for defining and exposing computational capabilities.

## 5. Compiler Architecture

The Compiler transforms Shark source definitions and computational expressions into representations suitable for analysis, generation, and execution.

Its responsibilities include:

- Lexical and syntactic analysis.
- AST construction.
- Symbol resolution.
- Type binding.
- Semantic validation.
- IR construction.
- IR transformations.
- Code generation.

The Compiler consumes the Core Model rather than defining a separate semantic model.

### 5.1 Schema Compilation

Schema compilation processes Shark IDL definitions.

It produces structured metadata and language-specific artifacts where required.

Schema compilation establishes type definitions and relationships that can be consumed by other Shark components.

### 5.2 Expression Compilation

Expression compilation transforms computational expressions into typed IR.

The IR represents the semantics of an expression after type resolution and semantic analysis.

This allows expressions to be analyzed and transformed independently of their original source syntax.

### 5.3 Code Generation

Code generation provides language-specific output.

C++ is an initial implementation target.

Additional language backends can be introduced without changing the shared Core Model.

Generated code is one way to access Shark capabilities; it is not the definition of the underlying data and computation semantics.

## 6. Intermediate Representation

IR provides a structured representation of logical computation.

It separates source-language syntax from computational semantics and provides a foundation for analysis, transformation, optimization, and lowering.

### 6.1 Typed IR

IR nodes that represent Shark data and computation must reference the corresponding TypeInfo and Function TypeInfo.

This preserves semantic consistency between the Compiler and Runtime.

IR may also contain compiler-specific constructs and temporary representations required during compilation.

Such constructs must not introduce conflicting definitions of Shark data types or function semantics.

### 6.2 IR Transformations

IR transformations operate on structured computational representations.

They may include:

- Constant evaluation.
- Expression simplification.
- Type-aware validation.
- Function resolution.
- Computation rewriting.
- Lowering to backend-specific representations.

The transformation infrastructure should remain independent of a particular source language.

### 6.3 IR and Runtime

IR describes logical computation.

Runtime provides the mechanisms to execute it.

IR should not directly encode assumptions about a particular Function Instance, physical data encoding, or hardware implementation unless those details are explicitly introduced during lowering or execution planning.

This separation preserves the ability to choose different implementations for the same logical operation.

## 7. Runtime Architecture

Runtime provides the execution foundation of Shark.

It consumes the common data and function models and provides the mechanisms needed to execute computational operations.

Its major responsibilities include:

- Type metadata access.
- Data representation management.
- Function registration and discovery.
- Function Instance management.
- Function dispatch.
- Computation execution.
- Execution resource management.

### 7.1 Type Runtime

Type Runtime provides runtime access to TypeInfo and associated type metadata.

It allows runtime components to inspect types without depending on the source-language compiler.

### 7.2 Data Runtime

Data Runtime provides the mechanisms for creating, accessing, and managing Value, Row, and Array.

It separates logical data representation from physical memory layout and encoding.

### 7.3 Function Runtime

Function Runtime manages Function TypeInfo and Function Instances.

It resolves logical function definitions to available implementations according to their signatures, constraints, and execution requirements.

Multiple implementations can serve the same function semantics.

### 7.4 Compute Runtime

Compute Runtime provides the mechanisms for executing operations and expressions.

It can support different execution strategies, including scalar and vectorized execution.

Execution strategy is an implementation concern and should not change the semantic identity of the function.

### 7.5 Resource Management

Runtime manages the resources required for computation.

This includes memory, execution contexts, and integration with different hardware and execution environments.

Resource management should remain independent of the logical data and function definitions.

## 8. Serialization and Data Exchange

Serialization provides the mechanisms for converting Shark data representations into external encodings and reconstructing them.

It is based on the shared type and data model.

### 8.1 Type-Driven Serialization

Serialization uses TypeInfo to understand the logical structure of data.

The same logical type may support different serialization formats without changing its identity.

### 8.2 Data Encoding

Array encoding and physical data layout are distinct from the logical Array abstraction.

Different encodings may be used according to storage, transmission, and execution requirements.

A receiving system reconstructs the logical data representation rather than requiring the sender's in-memory layout to be identical.

### 8.3 Data Exchange

Shark supports data exchange between different systems through serialization and transport mechanisms.

Value, Row, and Array can serve different exchange requirements.

Array is particularly suitable for batch-oriented data exchange and columnar computation.

Serialization defines data encoding and decoding. RPC and transport layers are responsible for communication and delivery.

## 9. Integration Architecture

Shark is designed to be integrated into different software environments.

Its shared model allows different systems to reuse the same data and computation semantics.

### 9.1 Traditional Programming

Programming languages can access Shark types, data representations, and functions through generated code and runtime interfaces.

This provides a way to use structured data processing and computational capabilities directly from general-purpose programs.

### 9.2 Data Processing Systems

Database and analytical systems can use Shark's data and function models as their underlying infrastructure.

They retain their own query languages, relational semantics, optimizers, and distributed execution policies.

Shark provides common data and computation capabilities beneath those systems.

### 9.3 AI Computing

AI systems can use Shark's type and data model to describe tensors and computational operations.

Different execution implementations can be registered under shared function semantics.

Hardware-specific execution remains an implementation responsibility.

### 9.4 AI Agents

AI Agents can discover and invoke functions exposed through Shark.

TypeInfo and Function TypeInfo provide structured information about input and output data and function semantics.

Agents can use this information to construct and validate computational expressions before submitting them for execution.

Planning, decision-making, and task orchestration remain responsibilities of the Agent layer.

### 9.5 Multimodal Systems

Multimodal systems can expose domain-specific operations through Servlet groups.

JSON, image, audio, video, and other data categories can use the same underlying type and function infrastructure.

The availability of an operation depends on the functions registered and exposed by the system.

## 10. Architectural Relationships

The major components have explicit responsibilities and boundaries.

| Component | Primary responsibility | Depends on |
|---|---|---|
| Core Model | Shared data and computation semantics | — |
| Compiler | Source analysis and compilation | Core Model |
| IR | Logical computation representation | Core Model |
| Runtime | Data and computation execution | Core Model |
| Serialization | Data encoding and reconstruction | Core Model |
| Integration Layer | Connect external systems and applications | Relevant Shark interfaces |

The Core Model does not depend on a particular compiler, IR implementation, programming language, or physical execution engine.

This dependency direction is fundamental to the architecture.

## 11. Evolution Strategy

Shark should evolve incrementally while preserving the integrity of its common model.

The development direction is:

1. Establish a stable schema and TypeInfo foundation.
2. Complete the common data representation model.
3. Establish the function and operator model.
4. Build the Runtime around shared type and function semantics.
5. Introduce typed IR and computational expression support.
6. Expand execution strategies and resource management.
7. Integrate data processing and AI computing systems.
8. Enable richer AI Agent workflows over the shared model.

The architecture does not require all subsystems to mature simultaneously.

However, new subsystems should follow the same semantic contracts and should not create competing definitions of core concepts.

## 12. Architecture Summary

Shark is organized around a common Data & Compute Model.

The Core Model defines the semantics of types, data, and functions.

The Compiler and IR provide mechanisms for expressing and transforming computation.

The Runtime provides execution capabilities.

Serialization provides data exchange.

Integration interfaces connect the infrastructure to programming languages, data systems, AI frameworks, and Agents.

The central architectural principle is:

**One common model, multiple representations, multiple execution strategies, and multiple application domains.**

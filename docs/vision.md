# Shark — Vision

## 1. Overview

Shark is a universal Data & Compute Infrastructure designed to unify data representation, type semantics, function capabilities, and computation execution across different software systems.

Modern software systems are built around increasingly diverse computational models:

- Traditional programming relies on programming languages, data structures, functions, and control flow.
- Data processing systems rely on schemas, relational operations, columnar data, and distributed execution engines.
- AI systems rely on tensors, computational graphs, specialized operators, and device runtimes.
- AI Agents rely on tools, function invocation, structured inputs and outputs, and dynamically composed workflows.

Although these systems perform fundamentally related operations on data, they often maintain independent type systems, data representations, function interfaces, and execution mechanisms.

Shark aims to establish a common foundation for these systems.

Rather than building another specialized programming language, database engine, or AI framework, Shark focuses on the underlying data and computation model that these systems can share.

Its long-term goal is to make data and computation capabilities universally accessible, composable, verifiable, and efficiently executable.

## 2. Why Shark

### 2.1 Fragmented Data and Computation Models

Different infrastructure systems have evolved their own representations and execution abstractions.

For example:

- IDL systems define schemas and generate language-specific data structures.
- Database systems define relational types, operators, and query execution models.
- Columnar systems define memory layouts and vector encodings.
- Machine learning frameworks define tensor types and computational operators.
- RPC systems define transport protocols and serialization formats.
- AI Agent frameworks define tools and function-calling interfaces.

These abstractions are individually useful, but their boundaries introduce repeated engineering work.

The same logical data may need to be represented through multiple schemas, converted between different memory layouts, and exposed through different function interfaces.

The same computational operation may also need separate implementations for scalar execution, batch processing, distributed execution, and AI workloads.

The problem is not that these systems lack abstractions. It is that their abstractions are generally designed around different infrastructure boundaries.

Shark seeks to establish common semantics beneath those boundaries.

### 2.2 The Cost of Language-Centric Programming

Traditional programming expresses computational intent through programming languages.

Developers must translate requirements into language syntax, data structures, algorithms, API calls, and execution logic.

AI-assisted programming has automated a significant portion of code production, but it largely retains the same model:

1. Understand the requested behavior.
2. Translate the behavior into a programming language.
3. Generate code and API calls.
4. Compile and execute the generated program.
5. Diagnose errors and revise the implementation.

This means AI still spends considerable effort dealing with language syntax, framework conventions, data conversions, and implementation details.

Shark explores a different direction: making structured logical expressions and computational models the primary means of expressing intent.

Programming languages remain important, but they no longer need to be the only interface through which computation is expressed.

## 3. Core Vision

Shark is built around one central idea:

**A common data and computation model should be shared by programming languages, data processing systems, AI systems, and intelligent agents.**

This model consists of several closely related foundations:

- **TypeInfo** defines shared type identity and semantics.
- **Value, Row, and Array** provide common forms of data representation.
- **Predicate** expresses type constraints and matching conditions.
- **Function TypeInfo** defines function identity and semantic signatures.
- **Function Instance** provides concrete implementations of functions.
- **Servlet** organizes related functions and operators.
- **Runtime** provides the execution environment.
- **IR** provides a structured representation for logical computation.

These components are not independent features assembled into a toolkit. They form a common infrastructure model.

Different systems can build their own domain-specific abstractions on top of this foundation without independently redefining the underlying data and computation semantics.

## 4. Unified Data Model

Data is the foundation of computation. Shark therefore places a shared type and data model at the center of its architecture.

### 4.1 TypeInfo

TypeInfo is the common type contract across Shark.

It provides a consistent understanding of type identity, structure, and semantics across schemas, compilers, data representations, functions, serialization, and runtime execution.

TypeInfo is independent of a particular programming language, compiler IR, or physical memory layout.

This separation allows different systems to share type semantics without requiring identical internal representations.

### 4.2 Value, Row, and Array

Shark defines three fundamental data representations:

- **Value**: a single value.
- **Row**: a structured record containing multiple fields.
- **Array**: a collection of values of a common type.

All three are described through the shared TypeInfo system.

They represent different ways of organizing data and do not require the same physical layout.

Array is particularly important because it provides a common data representation for batch processing, vectorized computation, machine learning, and bulk data exchange.

Tensor is represented as a type described by TypeInfo and can participate in the same data model.

### 4.3 Logical Types and Physical Representation

Logical type semantics must remain independent of physical representation.

A logical type describes what data means. Its physical representation determines how that data is stored and accessed.

Physical layouts and encodings may vary according to execution requirements, storage strategies, hardware, and serialization formats.

This separation allows Shark to support multiple physical implementations without fragmenting the logical type system.

## 5. Unified Function and Computation Model

Data alone is insufficient. Systems also need a common way to describe, discover, compose, and execute operations.

### 5.1 Function TypeInfo and Function Instance

Shark separates function semantics from function implementation.

Function TypeInfo defines a function's identity, signature, and semantic contract.

Function Instance provides a concrete implementation of that function.

A single Function TypeInfo may have multiple implementations, including scalar, vectorized, SIMD, and device-specific implementations.

This separation allows the same logical operation to execute through different implementations without changing its semantic identity.

### 5.2 Predicate

Predicate provides a mechanism for expressing constraints over types.

It enables type-aware validation, matching, and function applicability checks.

This is important for both static compilation and dynamic execution, where the system needs to determine whether an operation can be applied to particular data.

### 5.3 Servlet

Servlet is a grouping mechanism for related functions and operators.

For example:

- A JSON Servlet provides JSON-related operations.
- An aggregation Servlet provides aggregation operators.
- An image Servlet provides image-processing operations.
- An audio Servlet provides audio-processing operations.

Servlet organizes available computational capabilities without redefining the semantics of individual functions.

This allows applications and agents to discover and use operations according to the capabilities made available by the system.

### 5.4 Runtime

Runtime provides the execution foundation for Shark functions and computational expressions.

Its responsibilities include function registration and discovery, implementation selection, execution, and the management of execution resources.

The Runtime separates logical computation from the details of physical execution.

The same logical expression can therefore be executed through different strategies depending on data representation, available implementations, hardware, and execution environment.

## 6. A New Programming Paradigm

Shark explores a transition from language-centric programming toward model-centric programming.

In traditional programming, developers express computation through a programming language and its associated abstractions.

In AI-assisted programming, AI generates that language-level implementation.

Shark explores a further evolution:

**Humans express goals, AI organizes typed logical expressions, and the runtime executes them.**

This changes the role of AI in software development.

Instead of spending most of its effort translating intent into language syntax and low-level implementation details, AI can operate on structured computational concepts:

- Understanding input and output types.
- Discovering available functions and operators.
- Composing data transformations.
- Constructing computational expressions.
- Validating type compatibility and function constraints.
- Submitting expressions for execution.

The underlying model provides machine-verifiable semantics, while the Runtime handles execution details.

This does not eliminate programming languages. It changes their role: languages become one of several ways to express and interact with the underlying computational model.

## 7. Convergence of Programming, Data Processing, and AI

Shark aims to connect three major areas of software development.

### 7.1 Traditional Programming

Traditional programs can directly use structured data and computational capabilities provided by Shark.

Developers can compose functions and data operations without independently implementing the underlying data processing algorithms and execution mechanisms.

Operations such as filtering, joining, grouping, and aggregation can become general-purpose programming capabilities rather than capabilities accessible only through database-specific interfaces.

### 7.2 Large-Scale Data Processing

Data processing systems can build relational and analytical execution models on top of Shark.

SQL and other query languages can express domain-specific computation while reusing the shared type system, data representations, function semantics, and execution infrastructure.

Database-specific concerns such as relational algebra, query optimization, partitioning, and distributed execution remain responsibilities of their respective higher-level systems.

Shark provides the common foundation beneath them.

### 7.3 AI Computing and AI Agents

AI systems can use the same type and function model to describe tensors, computational operations, and execution requirements.

AI Agents can use structured function descriptions and type information to discover available capabilities, construct expressions, and execute multi-step tasks.

Rather than treating every tool as an isolated interface, Shark provides the possibility of organizing computational capabilities within a common, composable model.

These three areas retain their own domain-specific semantics, but can share the same underlying infrastructure.

## 8. Multimodal Data as a First-Class Application

Shark is not limited to conventional structured data.

Binary data, JSON, images, audio, video, and other multimodal data can participate in the same type and function model.

The availability of operations is determined by the functions and operators exposed by the system.

For example, a binary object does not automatically possess image-processing capabilities simply because its contents happen to represent an image.

When corresponding functions are made available, applications can use those functions to inspect, transform, and process the data.

This separation between data identity and available computational capabilities allows multimodal systems to evolve without requiring a separate programming model for every data category.

## 9. Design Principles

Shark follows several fundamental design principles.

### 9.1 Model First

The common data and computation model takes priority over individual languages, compilers, and execution engines.

Infrastructure components should build upon the shared model rather than independently redefining its semantics.

### 9.2 Semantic Consistency

The same logical type and function should retain consistent semantics across different representations, execution strategies, and environments.

### 9.3 Separation of Semantics and Implementation

Type identity, function semantics, physical representation, and concrete implementations are distinct concepts.

They should evolve independently where their responsibilities differ.

### 9.4 Composability

Data representations and computational operations should be composable through explicit types and function contracts.

The system should make it possible to combine capabilities across different application domains.

### 9.5 Execution Independence

Logical computation should not be unnecessarily tied to a particular physical layout, programming language, hardware target, or execution strategy.

### 9.6 Extensibility

New types, functions, implementations, and application domains should be introduced without requiring independent replacements of the entire data and computation model.

### 9.7 Verifiability

Structured types, function signatures, and constraints should provide machine-verifiable information.

This is particularly important for AI-generated expressions, dynamic function composition, and distributed execution.

## 10. Scope and Boundaries

Shark is intended to provide common infrastructure, not to replace every specialized system.

It does not aim to replace:

- Programming languages and their domain-specific language features.
- Database query languages and relational optimization systems.
- Specialized machine learning frameworks.
- GPU programming environments and hardware-specific runtimes.
- Distributed storage systems and communication protocols.
- AI Agent planning and decision-making mechanisms.

Instead, Shark aims to reduce the amount of duplicated infrastructure these systems need to build around types, data representation, function semantics, and computation execution.

Existing technologies can remain useful implementation foundations and integration targets.

## 11. Long-Term Direction

Shark's development should progress from a schema and compiler foundation toward a complete data and computation infrastructure.

The long-term direction includes:

1. Establishing a stable, language-independent TypeInfo and Schema model.
2. Completing the common Value, Row, and Array data representations.
3. Establishing the Function TypeInfo and Function Instance model.
4. Building the Runtime and its execution infrastructure.
5. Developing typed IR and composable computational expressions.
6. Supporting efficient scalar, vectorized, and hardware-specific execution.
7. Connecting traditional programming, data processing, and AI computing.
8. Enabling AI Agents to discover, compose, validate, and execute computational capabilities.

These are architectural goals, not claims that every capability is already implemented.

The implementation will evolve incrementally, while the common model remains the architectural foundation.

## 12. Final Vision

The next generation of programming should not be defined solely by improvements in programming languages or code-generation tools.

As AI becomes an increasingly important participant in software development, the underlying representation of data, computation, and executable capabilities becomes more important.

A system that can understand types, discover functions, compose logical expressions, verify their semantics, and execute them efficiently provides a stronger foundation for AI-driven programming than language-level code generation alone.

Shark aims to build that foundation.

**One unified data and computation model. Multiple programming paradigms. A common execution foundation.**


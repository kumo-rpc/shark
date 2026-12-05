# Shark Applications

## 1. Overview

Shark provides a unified Data & Compute Infrastructure for different programming and computing environments.

Its application model is based on a common foundation:

- TypeInfo defines shared type semantics.
- Value, Row, and Array provide common data representations.
- Function TypeInfo defines computational semantics.
- Function Instance provides concrete implementations.
- Servlet organizes related functions and operators.
- Typed IR represents logical computational expressions.
- Runtime provides execution capabilities.
- Serialization enables typed data exchange.

Different applications can reuse these components while retaining their own domain-specific semantics.

Shark does not attempt to replace every application framework or execution engine.

Instead, it provides common infrastructure that allows different systems to share data definitions, computational operations, and execution capabilities.

## 2. Application Domains

Shark targets several major application domains:

1. Traditional Programming.
2. Data Processing.
3. AI Computing.
4. Multimodal Computing.
5. AI Agents.

These domains have different requirements, but they share fundamental needs for structured data, type information, computational operations, and execution.

## 3. Traditional Programming

### 3.1 Overview

Traditional programming is the foundation of software development.

Applications define data structures, implement functions, and execute operations through programming languages and runtime environments.

However, data types, serialization, computational operations, and runtime behavior are often tightly coupled to individual languages and frameworks.

Shark provides a common model that can be used across these boundaries.

### 3.2 Shared Data Definitions

Shark schemas define logical data structures independently of a particular target language.

TypeInfo provides a shared description of these structures.

Language-specific code generation can produce representations suitable for application development.

This allows different languages and systems to share the same logical data definitions.

### 3.3 Shared Functions

Function TypeInfo provides structured definitions of computational operations.

Applications can discover and invoke supported functions through the Shark Function Model.

Different implementations may provide optimized execution for different environments without changing the logical function definition.

### 3.4 Data Exchange

Serialization provides a common mechanism for exchanging typed data between applications.

Applications can use the same logical type definitions across different serialization formats.

### 3.5 Application Scenarios

Examples include:

- Shared data models across services.
- Cross-language data exchange.
- Common serialization infrastructure.
- Reusable computational functions.
- Typed interfaces between application components.

Shark does not replace general-purpose programming languages or application frameworks.

It provides common data and computation infrastructure that those systems can reuse.

## 4. Data Processing

### 4.1 Overview

Data processing systems operate on large collections of structured or semi-structured data.

Their workloads often require filtering, projection, transformation, aggregation, joins, and other computational operations.

Shark provides a common data and function foundation for these operations.

### 4.2 Array-Oriented Computation

Array is the primary batch-oriented data representation in Shark.

It provides a common abstraction for processing collections of values.

Array-oriented Function Instances can execute operations over batches directly.

This provides a foundation for vectorized and columnar computation.

### 4.3 Function Reuse

Data processing systems can use functions defined through the Shark Function Model.

The same logical function may have different implementations for scalar and batch execution.

Runtime can select a suitable implementation according to the execution environment.

### 4.4 Query Processing Integration

Shark can provide shared types, data representations, functions, and execution capabilities to SQL engines and other data processing systems.

A higher-level query engine remains responsible for relational semantics.

These responsibilities may include:

- SQL parsing and binding.
- Relational algebra.
- Query optimization.
- Join planning.
- Aggregation semantics.
- Window operations.
- Query execution planning.

Shark provides the common infrastructure beneath these domain-specific operations.

### 4.5 Distributed Data Processing

Distributed data processing systems require consistent type definitions and function semantics across nodes.

Shark provides shared TypeInfo and Function TypeInfo definitions.

Each node may use different local implementations while preserving the same logical computational contracts.

### 4.6 Application Scenarios

Examples include:

- Batch data transformation.
- Columnar processing.
- Vectorized computation.
- Reusable data processing functions.
- Typed data exchange between processing systems.
- Integration with SQL execution engines.

## 5. AI Computing

### 5.1 Overview

AI computing involves computational workloads operating on tensors, structured inputs, model data, and specialized operations.

These workloads require consistent type descriptions and computational interfaces across software and hardware environments.

Shark provides a common data and function model that can be integrated into AI computing systems.

### 5.2 Tensor Types

Tensor is a logical type described through TypeInfo.

It is not a fourth fundamental data representation alongside Value, Row, and Array.

A Tensor may appear as:

- A Value.
- A field within a Row.
- An element within an Array.

Its logical semantics are defined by TypeInfo, while its physical representation and execution requirements belong to the relevant runtime and backend layers.

### 5.3 AI Functions

AI-related operations can be represented through Function TypeInfo.

Examples may include:

- Tensor transformations.
- Matrix operations.
- Embedding operations.
- Similarity calculations.
- Model inference operations.
- Specialized numerical computations.

Concrete implementations may use CPU, SIMD, GPU, or other execution environments.

The logical function contract remains independent of the selected implementation.

### 5.4 Integration with AI Frameworks

Shark is not intended to replace machine learning frameworks.

AI frameworks may continue to provide:

- Model definitions.
- Automatic differentiation.
- Training workflows.
- Specialized computational graphs.
- Model optimization.
- Device-specific execution.

Shark provides shared type semantics, data representations, function descriptions, and runtime integration capabilities.

### 5.5 Application Scenarios

Examples include:

- Typed tensor data exchange.
- Reusable numerical functions.
- Integration between AI frameworks and data processing systems.
- Common function descriptions across execution environments.
- Shared computational infrastructure for AI-related applications.

## 6. Multimodal Computing

### 6.1 Overview

Multimodal computing involves data and operations associated with different media and content types.

Examples include:

- Images.
- Audio.
- Video.
- Text.
- Documents.
- Other binary or structured content.

Different modalities require different operations and processing implementations.

Shark provides a common mechanism for describing the associated data types and computational functions.

### 6.2 Data Representation

Multimodal content can be represented using the common Shark Data Model.

Binary data remains binary data unless its logical type provides additional semantics.

A binary payload does not automatically become an image, audio stream, or document merely because of its contents.

The corresponding logical type and metadata must describe the intended interpretation.

### 6.3 Function Organization

Related multimodal operations can be organized into Servlets.

For example:

**Image Servlet**

- Image decoding.
- Image resizing.
- Cropping.
- Image encoding.

**Audio Servlet**

- Audio decoding.
- Resampling.
- Transcription.
- Audio transformation.

**Document Servlet**

- Document parsing.
- Text extraction.
- Metadata extraction.
- Document conversion.

These examples are illustrative functional groupings rather than a mandatory built-in catalog.

### 6.4 Implementation Diversity

Multimodal operations may require different libraries, hardware, and execution environments.

Function TypeInfo defines the logical operation.

Function Instances provide the available implementations.

Runtime resolves and executes a suitable implementation.

This allows applications to use consistent function descriptions while implementation details remain independent.

### 6.5 Application Scenarios

Examples include:

- Image processing pipelines.
- Audio transformation.
- Document processing.
- Multimodal data exchange.
- Composable media processing operations.

## 7. AI Agents

### 7.1 Overview

AI Agents increasingly need to interact with structured data and computational capabilities.

Traditional tool interfaces often expose operations through names, textual descriptions, and manually defined parameter structures.

Shark provides a more structured foundation based on shared type and function semantics.

An Agent can discover available operations, understand their input and output types, validate compatibility, and compose computational expressions.

### 7.2 Function Discovery

Servlet provides a way to organize related functions into discoverable groups.

An Agent can inspect a Servlet to discover available operations.

Each operation is described by Function TypeInfo.

### 7.3 Type-Aware Understanding

TypeInfo provides structured descriptions of data.

Function TypeInfo provides structured descriptions of computational operations.

Together, they allow an Agent to reason about:

- Available data types.
- Function parameters.
- Return types.
- Type constraints.
- Function relationships.

This reduces dependence on informal descriptions alone.

### 7.4 Expression Construction

An Agent can compose functions into typed computational expressions.

The resulting expression can be submitted to the Shark Compiler for semantic analysis and Typed IR generation.

Type binding and constraint validation help determine whether connected operations are compatible.

### 7.5 Runtime Execution

After compilation and validation, Runtime executes the resulting expression.

Runtime resolves logical function references to available Function Instances.

The Agent does not need to select local function pointers or manage hardware-specific implementation details.

### 7.6 Separation of Responsibilities

Shark provides the structured data and computation foundation.

The Agent remains responsible for higher-level intelligence.

These responsibilities include:

- Understanding user goals.
- Planning tasks.
- Selecting strategies.
- Managing context.
- Evaluating results.
- Deciding subsequent actions.

Shark does not attempt to replace Agent planning or decision-making systems.

### 7.7 Application Scenarios

Examples include:

- Typed tool discovery.
- Function composition.
- Structured data transformation.
- Multimodal processing workflows.
- Execution of validated computational expressions.

## 8. Cross-Domain Reuse

The central value of Shark is that different application domains can reuse the same underlying model.

For example, a function that transforms an Array of values can be used by:

- A traditional application.
- A data processing engine.
- An AI computing system.
- An Agent-generated expression.

The application context may differ, but the underlying type and function semantics remain consistent.

### 8.1 Shared Type System

TypeInfo provides a common description of logical types across application domains.

### 8.2 Shared Data Model

Value, Row, and Array provide common data representations.

### 8.3 Shared Function Model

Function TypeInfo and Function Instance separate computational semantics from implementation.

### 8.4 Shared Runtime

Runtime provides common mechanisms for function resolution, implementation selection, and execution.

### 8.5 Shared Serialization

Serialization enables typed data exchange across application and process boundaries.

## 9. Application Integration Architecture

Shark integrates with higher-level systems through its common semantic and execution infrastructure.

A simplified relationship is:

```text
+------------------+  +------------------+
| Traditional Apps |  | Data Processing  |
+------------------+  +------------------+
          |                    |
          +----------+---------+
                     |
+------------------+ |
|   AI Computing   |-+
+------------------+ |
                     |
+------------------+ |
|    AI Agents     |-+
+------------------+ |
                     |
+------------------+ |
| Multimodal Apps  |-+
+------------------+ |
                     v
          +----------------------+
          |   Shark Compiler     |
          |      Typed IR        |
          +----------------------+
                     |
                     v
          +----------------------+
          |    Shark Runtime     |
          +----------------------+
                     |
          +----------+-----------+
          |          |           |
          v          v           v
       TypeInfo   Data Model  Function Model
                     |
                     v
          +----------------------+
          |   Serialization      |
          +----------------------+
```

This diagram illustrates conceptual integration rather than a mandatory call sequence.

Applications may use different subsets of Shark capabilities.

Some applications may only need schema definitions and serialization, while others may use Typed IR and Runtime execution.

## 10. Scope and Boundaries

Shark provides common data and computation infrastructure.

It does not attempt to replace the following systems.

| System Category | Existing Responsibility | Shark's Role |
|---|---|---|
| Programming Languages | General-purpose programming | Shared data and function semantics |
| Application Frameworks | Application lifecycle and services | Typed application integration |
| SQL Engines | Relational query semantics and optimization | Common types, data, and functions |
| ML Frameworks | Model training and automatic differentiation | Shared data and computational interfaces |
| GPU Runtimes | Device execution and resource management | Function integration and dispatch foundation |
| Storage Systems | Persistence and storage management | Typed data representation and serialization |
| Distributed Systems | Scheduling and communication | Portable metadata and execution integration |
| AI Agent Frameworks | Planning and decision-making | Typed capability discovery and execution |

The objective is integration and reuse, not wholesale replacement.

## 11. Long-Term Direction

Shark aims to make data and computation capabilities reusable across different programming and computing paradigms.

In the long term, this may enable a workflow in which:

1. Applications define or discover typed data.
2. Computational functions are discovered through structured metadata.
3. Logical expressions are constructed from those functions.
4. The compiler validates and produces Typed IR.
5. Runtime selects suitable implementations.
6. Results are returned through the common Data Model.
7. Serialization enables exchange with external systems.

AI Agents may participate in this workflow by translating high-level goals into typed computational expressions.

This is a long-term direction, not a claim that every capability is currently implemented.

## 12. Summary

Shark provides a common Data & Compute foundation for traditional programming, data processing, AI computing, multimodal applications, and AI Agents.

Different application domains retain their own specialized semantics and workflows.

They share a common foundation for:

- Type definitions.
- Data representations.
- Function semantics.
- Computational expressions.
- Runtime execution.
- Serialization.

The central principle is:

**Different application domains, one shared data and computation model, and a common execution foundation.**

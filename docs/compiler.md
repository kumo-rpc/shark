# Shark Compiler

## 1. Overview

Shark Compiler translates Shark definitions and expressions into compiler artifacts that can be consumed by the Shark Runtime and other integrated systems.

It is built around the shared Shark Type System, Data Model, and Function Model.

The compiler is responsible for understanding source definitions, resolving symbols, validating types and constraints, and producing structured representations for downstream consumers.

Its primary responsibilities include:

- Parsing Shark source files.
- Constructing and maintaining AST representations.
- Resolving declarations and references.
- Building type and symbol information.
- Binding generic parameters and type constraints.
- Validating semantic relationships.
- Producing TypeInfo and related metadata.
- Compiling computational expressions into typed IR.
- Generating language-specific code where required.

The compiler does not own the runtime semantics of data or functions. Those are defined by the common Shark model.

## 2. Compiler Design Principles

### 2.1 Model-Driven Compilation

The compiler is built around the shared Shark semantic model.

TypeInfo, Function TypeInfo, and other schema-level metadata are not merely compiler implementation details.

They represent contracts that can be consumed by the Runtime, Serialization, and external systems.

Compiler-generated artifacts should preserve these contracts rather than introducing independent interpretations.

### 2.2 Separate Syntax from Semantics

The AST represents source syntax.

Semantic analysis resolves the meaning of declarations, references, types, and expressions.

Typed IR represents validated computational semantics.

These representations serve different purposes and should remain distinct.

### 2.3 Separate Schema and Expression Compilation

Schema definitions and computational expressions have different compilation goals.

Schema Compilation establishes the definitions and metadata used by the system.

Expression Compilation translates computational expressions into typed logical representations.

They share semantic infrastructure but have different outputs and execution implications.

### 2.4 Language Independence

The core semantic model should not depend on a particular target programming language.

Language-specific code generation is a backend responsibility.

A C++ backend, for example, should translate Shark definitions into C++ representations without making C++ language constructs the source of Shark type semantics.

### 2.5 Runtime Independence

Logical compilation should not require binding expressions to local Function Instances.

Compiled expressions should refer to logical function definitions.

Runtime resolves those references to available implementations during execution.

## 3. Compiler Architecture

The compiler is organized into several logical stages.

### 3.1 Lexical Analysis

The lexer converts source text into tokens.

It is responsible for recognizing the lexical elements of the Shark language, including:

- Identifiers.
- Keywords.
- Literals.
- Operators.
- Punctuation.
- Comments.
- Invalid lexical sequences.

The lexer preserves the source information needed by subsequent compiler stages.

### 3.2 Parsing

The parser transforms tokens into an Abstract Syntax Tree.

The AST represents the syntactic structure of source definitions and expressions.

It should preserve the distinctions expressed by the language grammar rather than prematurely converting all constructs into semantic objects.

### 3.3 AST

The AST is the compiler's structural representation of source code.

It represents declarations, type expressions, annotations, constraints, expressions, and other language constructs.

The AST is not the final semantic model.

A syntactically valid AST may still contain unresolved references or invalid type relationships.

### 3.4 Symbol Resolution

Symbol resolution establishes the relationships between declarations and references.

It is responsible for resolving:

- Packages.
- Imports.
- Type declarations.
- Function declarations.
- Generic parameters.
- Constants.
- Other named entities.

Symbol resolution provides the foundation for semantic binding.

### 3.5 Type Binding

Type binding connects source-level type expressions with the shared Shark Type System.

It resolves declared and referenced types into semantic type information.

It is responsible for:

- Resolving type references.
- Binding generic arguments.
- Evaluating type relationships.
- Applying type constraints.
- Establishing structured type definitions.
- Validating type compatibility.

Type binding must distinguish logical type semantics from physical type information.

### 3.6 Semantic Validation

Semantic validation checks whether the source definitions and expressions satisfy the Shark language and model rules.

Examples include:

- Valid declaration relationships.
- Valid type references.
- Generic constraint satisfaction.
- Function signature consistency.
- Valid inheritance or composition relationships.
- Valid expression types.
- Valid references to imported definitions.

Semantic validation should report errors at the appropriate source locations.

### 3.7 Compilation Outputs

The compiler may produce different artifacts according to the compilation task.

These include:

- TypeInfo metadata.
- Function TypeInfo metadata.
- Schema-related metadata.
- Typed IR.
- Generated source code.
- Other backend-specific artifacts.

Not every compilation task needs to produce every artifact.

## 4. Schema Compilation

### 4.1 Definition

Schema Compilation processes Shark declarations and produces semantic schema artifacts.

Its purpose is to establish the type and function definitions used by applications, Runtime, Serialization, and other systems.

Schema Compilation is not ordinary expression execution.

It builds the semantic model on which subsequent compilation and runtime operations depend.

### 4.2 Schema Definitions

Schema definitions may include:

- Packages.
- Imports.
- Primitive and enumerated types.
- Structured types.
- Composite types.
- Generic declarations.
- Type constraints.
- Annotations.
- Function definitions.
- Other schema-level declarations.

The compiler resolves these declarations and constructs their semantic relationships.

### 4.3 TypeInfo Generation

The compiler produces TypeInfo representations for declared types.

TypeInfo describes the logical identity and structure of those types.

The generated TypeInfo must be independent of a particular target language's object layout.

Language-specific representations may be generated separately.

### 4.4 Function TypeInfo Generation

Function declarations establish logical function definitions.

The compiler resolves parameter types, return types, and associated constraints.

It produces Function TypeInfo that can be referenced by expressions and consumed by Runtime and other systems.

Function implementation registration is a separate concern.

### 4.5 Dependency Resolution

Schema declarations may depend on other declarations.

The compiler must establish valid dependency relationships and determine an appropriate processing order.

For example, a structured type may depend on another type declared in the same file or imported from another package.

Declaration order in source code does not necessarily determine semantic dependency order.

The compiler should use the resolved dependency graph when processing declarations and generating dependent artifacts.

### 4.6 Schema Artifacts

Schema Compilation may produce:

- Type metadata.
- Function metadata.
- Schema-level dependency information.
- Generated language representations.
- Other artifacts required by downstream tools.

These outputs should preserve the same logical definitions across different backends.

## 5. Expression Compilation

### 5.1 Definition

Expression Compilation translates computational expressions into typed logical representations.

It resolves the expressions against the shared TypeInfo and Function TypeInfo definitions.

Its primary output is Typed IR.

### 5.2 Expression Analysis

Expression analysis determines the meaning of each expression.

It includes:

- Symbol resolution.
- Type resolution.
- Function resolution.
- Generic type binding.
- Predicate evaluation.
- Type compatibility checking.
- Return type determination.

The result is an expression whose semantic relationships have been established.

### 5.3 Function Resolution

A function call must resolve to a logical function definition.

The compiler validates the call against Function TypeInfo.

It checks the parameter types and applicable constraints.

The compiler should not bind the call directly to a concrete Function Instance during ordinary logical expression compilation.

Implementation selection belongs to Runtime or a later execution-planning stage.

### 5.4 Typed IR Generation

After semantic analysis, the compiler generates Typed IR.

Typed IR represents the validated computational expression.

Its nodes carry or reference the semantic type information required to interpret the expression.

Function invocation nodes reference Function TypeInfo.

Typed IR is independent of local runtime function pointers, device contexts, and other implementation-specific resources.

## 6. Typed Intermediate Representation

### 6.1 Purpose

Typed IR provides a structured representation of computational semantics between source-level expressions and execution backends.

It separates source-language syntax from downstream execution and code generation.

Typed IR is not simply a copy of the AST.

It represents expressions after symbol resolution, type binding, and semantic validation.

### 6.2 Type References

IR nodes use the shared Shark TypeInfo system to represent their logical types.

This avoids introducing an incompatible type interpretation inside the expression representation.

The IR may contain additional structural information required for optimization and lowering, but that information must not redefine the underlying logical type semantics.

### 6.3 Function References

Function calls in IR refer to Function TypeInfo.

The IR describes which logical operation is being performed.

It does not ordinarily select a specific Function Instance.

This keeps the expression independent of the local execution environment.

### 6.4 IR and AST Separation

AST and IR have different responsibilities.

| AST | Typed IR |
|---|---|
| Represents source syntax | Represents computational semantics |
| Preserves source constructs | Represents resolved operations |
| Contains unresolved references during parsing | Uses resolved semantic references |
| Supports diagnostics and source-oriented tooling | Supports analysis, transformation, and lowering |
| Reflects the source language | Serves downstream execution and code generation |

The compiler should not force runtime or execution-oriented optimizations into the AST.

## 7. IR Passes

Typed IR provides a foundation for structured transformation.

A Pass operates on IR to analyze, validate, simplify, or transform expressions.

Possible categories include:

- Semantic validation.
- Type-related analysis.
- Constant evaluation.
- Expression simplification.
- Function normalization.
- Lowering.
- Backend preparation.

Passes should preserve the logical semantics of the original expression unless a transformation explicitly changes the represented operation according to defined rules.

### 7.1 Pass Independence

Passes should operate on explicit IR structures and semantic metadata.

They should not depend on accidental properties of source declaration order or generated language object layouts.

### 7.2 Pass Manager

A Pass Manager coordinates the execution of compiler passes.

It provides a structured way to organize transformations and validation stages.

The exact pass ordering and dependency mechanism are implementation concerns.

## 8. Code Generation

### 8.1 Backend Architecture

Code generation translates compiler artifacts into a target representation.

A backend is responsible for mapping Shark semantic constructs to the corresponding target-language constructs.

The backend must preserve the logical meaning defined by Shark.

### 8.2 C++ Backend

The C++ backend generates C++ code for supported Shark declarations and other applicable compilation outputs.

It may generate:

- Type representations.
- Structured data access.
- Metadata definitions.
- Runtime integration code.
- Other target-specific artifacts.

Generated C++ code is an implementation representation, not the source of Shark's logical type semantics.

### 8.3 Backend Independence

The semantic model should remain independent of any single backend.

Adding another backend should not require redefining TypeInfo or Function TypeInfo.

Backend-specific differences belong in code generation and integration layers.

### 8.4 Compiler and Native Toolchains

The Shark compiler and a native compiler have distinct responsibilities.

For example, the Shark compiler may generate C++ source code, while a C++ compiler performs native compilation and linking.

The native compiler is not responsible for understanding Shark schema semantics.

## 9. Schema Compilation and Expression Compilation

Schema Compilation and Expression Compilation share common semantic infrastructure but serve different purposes.

| Aspect | Schema Compilation | Expression Compilation |
|---|---|---|
| Primary input | Type and function declarations | Computational expressions |
| Main responsibility | Establish semantic definitions | Resolve and validate computation |
| Semantic foundation | TypeInfo and Function TypeInfo | TypeInfo and Function TypeInfo |
| Primary output | Schema metadata and generated artifacts | Typed IR |
| Execution implication | Defines available semantic contracts | Describes logical computation |

Schema Compilation establishes the definitions used by Expression Compilation.

Expression Compilation consumes those definitions to produce typed computational expressions.

The two processes should not be forced into a single output model.

## 10. Compiler and Runtime

Compiler and Runtime are separate components connected through shared semantic artifacts.

Compiler responsibilities include:

- Parsing and semantic analysis.
- Type binding.
- Constraint validation.
- Typed IR generation.
- Code generation.

Runtime responsibilities include:

- Type interpretation.
- Data access.
- Function Instance registration.
- Function dispatch.
- Expression execution.
- Resource management.

The compiler describes what an expression means.

Runtime determines how that expression is executed in the current environment.

This boundary prevents compiler outputs from becoming unnecessarily coupled to local implementation resources.

## 11. Compiler and Serialization

The compiler produces type-related metadata and generated representations that may be consumed by Serialization.

The Serializer uses TypeInfo and data access capabilities to encode and decode data.

The compiler should not embed every serialization algorithm into generated objects.

Multiple serialization formats should be able to reuse the same logical type definitions and data model.

Generated code may provide efficient access to data, while the Serializer remains responsible for format-specific processing.

## 12. Compiler and External Systems

The compiler provides semantic artifacts that can be consumed by systems beyond the Shark Runtime.

Examples include:

### 12.1 Traditional Applications

Generated language representations allow applications to use Shark-defined types and metadata.

### 12.2 Data Processing Systems

Typed IR and schema metadata can provide a foundation for integration with data processing engines.

A higher-level engine remains responsible for its own query semantics and execution planning.

### 12.3 AI Computing Systems

TypeInfo and Function TypeInfo provide structured information about data and computational operations.

Typed expressions can provide a machine-readable representation of computation.

Specialized AI execution systems remain responsible for their domain-specific graph and device semantics.

### 12.4 AI Agents

Agents can use schema and function metadata to understand available types and operations.

They may construct expressions that can be validated and compiled into Typed IR.

Agent planning and decision-making are outside the compiler's responsibilities.

## 13. Diagnostics and Error Reporting

Compiler diagnostics are an essential part of the compilation process.

The compiler should distinguish different classes of errors.

Examples include:

- Lexical errors.
- Syntax errors.
- Unresolved symbols.
- Invalid type references.
- Generic constraint violations.
- Invalid function calls.
- Type incompatibility.
- Invalid declaration relationships.
- Backend generation errors.

Diagnostics should provide source locations and sufficient context to identify the underlying problem.

Errors discovered during semantic analysis should not be silently converted into runtime behavior.

## 14. Compiler Requirements

The Shark Compiler should satisfy the following requirements:

1. Provide a clear separation between lexical analysis, parsing, semantic analysis, and code generation.
2. Maintain an AST that represents source syntax.
3. Resolve declarations and references through explicit symbol information.
4. Use the shared TypeInfo system for type binding.
5. Support generic parameters and composable type constraints.
6. Establish semantic dependency relationships between declarations.
7. Support separate Schema Compilation and Expression Compilation workflows.
8. Produce Function TypeInfo for logical function definitions.
9. Produce Typed IR for validated computational expressions.
10. Keep Typed IR independent of local Function Instances.
11. Support structured IR transformations through passes.
12. Keep semantic definitions independent of target-language representations.
13. Support backend-specific code generation.
14. Provide actionable diagnostics.
15. Produce artifacts that can be consumed by Runtime and external systems.

## 15. Summary

Shark Compiler translates source definitions and expressions into shared semantic artifacts and executable representations.

Its architecture separates source syntax, semantic definitions, typed expressions, and target-specific code generation.

The two principal compilation workflows are:

```text
Schema Compilation:

Shark Source
     |
     v
Lexer / Parser
     |
     v
AST
     |
     v
Symbol Resolution
     |
     v
Type Binding
     |
     v
Semantic Validation
     |
     v
TypeInfo / Function TypeInfo
     |
     v
Schema Artifacts / Code Generation
```

```text
Expression Compilation:

Expression Source
     |
     v
Lexer / Parser
     |
     v
AST
     |
     v
Symbol Resolution
     |
     v
Type Binding
     |
     v
Semantic Validation
     |
     v
Typed IR
     |
     v
IR Passes
     |
     v
Backend / Runtime Integration
```

Both workflows share the same semantic foundation but produce different artifacts.

**One shared semantic model, separate compilation workflows, and multiple downstream consumers.**

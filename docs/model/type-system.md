# Shark Type System

## 1. Overview

Shark defines a unified type system centered around TypeInfo.

TypeInfo provides a common description of type identity, structure, and semantics across the entire Shark infrastructure.

It is shared by:

- Schema and IDL definitions.
- Compiler and semantic analysis.
- Intermediate Representation (IR).
- Value, Row, and Array.
- Function TypeInfo and Function Instance.
- Runtime type inspection and dispatch.
- Serialization and data exchange.

The type system is independent of a particular programming language, compiler IR, physical memory layout, or execution engine.

Its purpose is to establish a stable semantic foundation that allows different systems to understand and operate on the same types.

## 2. TypeInfo

### 2.1 Definition

TypeInfo is the common metadata representation of a type in Shark.

It describes what a type is, rather than prescribing a single way to store, access, serialize, or execute values of that type.

A TypeInfo definition may describe:

- Type identity.
- Type category.
- Logical semantics.
- Structural information.
- Relationships with other types.
- Type-specific metadata.

TypeInfo is intended to be usable independently of the compiler that originally processed the type definition.

This makes it possible for different languages and runtime components to share the same type information.

### 2.2 Type Identity

A type needs an identity that remains meaningful across different components and execution environments.

Type identity is not the same as:

- A source-language type name.
- A compiler-local symbol identifier.
- A memory address.
- A physical storage type.
- An IR-local type identifier.

Names and compiler symbols are useful for source-level resolution, but they should not be the sole basis of cross-system type identity.

Shark requires type identity to be suitable for schema references, runtime metadata, serialization, and distributed environments.

The identity mechanism must account for stability and consistency across independently operating components.

### 2.3 Type Structure

TypeInfo describes the structure and semantics of a type.

Depending on the type category, this may include:

- Primitive type information.
- Enumeration definitions.
- Struct fields.
- Field types and relationships.
- Composite type structure.
- Type-specific metadata.

Structured types can reference other TypeInfo definitions.

This allows complex data structures to be described through reusable type metadata rather than duplicated definitions in each subsystem.

### 2.4 Type Metadata and Runtime Values

TypeInfo describes types, not individual runtime values.

A Value, Row, or Array uses TypeInfo to establish its logical interpretation.

The data itself is stored and managed through the corresponding data representation and physical storage mechanisms.

This separation allows type metadata to be shared and reused independently of the lifetime of individual data objects.

## 3. Logical and Physical Types

Shark separates logical type semantics from physical representation.

### 3.1 Logical Types

A logical type describes the meaning and interpretation of data.

Examples include:

- Boolean.
- Integer.
- Floating-point number.
- String.
- Binary.
- Enumeration.
- Timestamp.
- UUID.
- Struct.
- Array.
- Tensor.

Logical types define semantic properties that must remain consistent across different storage and execution implementations.

For example, a timestamp is a logical time-related type. Its physical representation may use an integer storage format, but that does not make it semantically equivalent to an ordinary integer.

### 3.2 Physical Types

A physical type describes how data is represented at the storage level.

Examples include:

- Fixed-width integers.
- Floating-point values.
- Bit representations.
- Fixed-width binary storage.
- Variable-width data storage.
- Composite physical structures.

Multiple logical types may share the same physical representation.

Conversely, a logical type may have different physical representations depending on its implementation requirements.

Physical representation must not redefine logical type identity.

### 3.3 Separation of Responsibilities

The distinction can be summarized as follows:

| Concept | Responsibility |
|---|---|
| Logical Type | Defines data meaning and semantics |
| Physical Type | Defines low-level representation |
| Data Layout | Defines memory organization and access |
| Encoding | Defines a particular physical representation strategy |
| Serialization | Defines external encoding and reconstruction |

These concepts are related but are not interchangeable.

TypeInfo provides the type-level semantic foundation. Physical layout and encoding mechanisms operate according to the requirements of the data representation and execution environment.

## 4. Type Categories

Shark's type system must support both simple and composite types.

### 4.1 Primitive Types

Primitive types describe fundamental values such as booleans, integers, floating-point numbers, and other built-in scalar types.

They provide the basic building blocks for more complex types.

### 4.2 Enumeration Types

Enumeration types define a finite set of named values.

Their logical identity and declared values are part of the type definition.

Their physical representation is determined separately.

### 4.3 Structured Types

Structured types describe records composed of multiple fields.

Each field has its own type information and associated metadata.

Struct types provide the foundation for Row-oriented data representation and nested data structures.

### 4.4 Composite Types

Composite types describe types constructed from or containing other types.

Their structure is represented through TypeInfo relationships.

This provides a common mechanism for describing nested and compound data without requiring each subsystem to introduce its own independent type definitions.

### 4.5 Array Types

Array is a fundamental data representation in Shark.

Its element type is described through TypeInfo.

Array is not merely a collection of independently allocated Value objects. Its physical representation and encoding are handled separately.

The logical type information describes the element semantics and relevant array type properties.

### 4.6 Tensor Types

Tensor is a type described by TypeInfo.

Its type semantics may include information such as:

- Element type.
- Shape.
- Rank.
- Other tensor-specific properties.

Tensor participates in the common Shark data model.

It can be represented as a Value, appear as a field in a Row, or be an element type within an Array where the corresponding representation supports it.

Tensor does not introduce a separate foundational data representation alongside Value, Row, and Array.

## 5. Type Relationships

TypeInfo definitions may reference other types.

These relationships allow Shark to describe complex schemas and type structures.

Examples include:

- A Struct field referencing another type.
- An Array describing its element type.
- A Tensor describing its element type.
- A composite type referencing its constituent types.

Type relationships must be represented independently of source-language declarations.

This allows the same type structure to be consumed by different compilers, runtimes, and external systems.

## 6. Type Predicate

Predicate provides a mechanism for expressing constraints and conditions over types.

It is an important part of Shark's type system because type identity alone is insufficient for all forms of type matching and function applicability.

### 6.1 Purpose

Predicate allows type-related conditions to be expressed in a composable form.

It can be used for:

- Type constraints.
- Generic parameter validation.
- Function signature matching.
- Function applicability checks.
- Type-aware compilation and runtime decisions.

### 6.2 Built-in Predicates

Examples include:

```text
is_integer
is_numeric
is_array
is_string
is_void
is_subclass_of<Point>
```

Predicates can be combined using logical operators.

For example:

```text
(is_integer or is_string) and not is_void
```

These expressions describe conditions over types rather than values.

### 6.3 Predicate and Generic Constraints

Generic constraints use Predicate to restrict the types accepted by generic parameters.

For example:

```text
T[is_integer]
```

This expresses a constraint on the type parameter T.

Predicate is not itself a generic type system. It provides the condition-evaluation mechanism used by generic constraints and other type-aware operations.

### 6.4 Predicate Evaluation

Predicate evaluation requires access to the relevant type information.

A predicate such as `is_integer` operates on a type description, including the associated physical type information required for determining whether the condition is satisfied.

Predicate definitions should be reusable across compilation and runtime contexts where their semantics apply.

## 7. TypeInfo Across Shark Components

TypeInfo is designed to be shared across the major Shark subsystems.

### 7.1 Schema and IDL

The IDL compiler defines and resolves type declarations.

After semantic analysis, these declarations are represented through the common type metadata model.

The resulting type information is not limited to generated source code.

It can also be consumed by runtime and other infrastructure components.

### 7.2 Compiler

The Compiler uses TypeInfo for type binding, semantic validation, generic constraints, and expression analysis.

Compiler-local symbols and AST nodes are compilation structures. They are not substitutes for the shared TypeInfo model.

### 7.3 IR

Typed IR references Shark TypeInfo for data types and Function TypeInfo for function semantics.

IR may introduce temporary compiler-specific types and representations, but types representing Shark data must remain connected to the shared type model.

### 7.4 Runtime

Runtime uses TypeInfo to inspect and interpret data.

It should not need to reconstruct type semantics from generated C++ classes or compiler-specific structures.

This allows runtime operations to work with types independently of their original source language.

### 7.5 Serialization

Serialization uses TypeInfo to understand the logical structure of data.

Different wire formats and encoding strategies can represent the same logical type without changing its identity.

### 7.6 Distributed Systems

Distributed components need to agree on the meaning of shared types.

Type identity and metadata must therefore be suitable for cross-process and cross-node use.

A distributed environment must be able to determine whether independently obtained type descriptions refer to compatible type definitions.

## 8. Type System and Function Model

Function semantics depend on the type system.

Function TypeInfo describes the types of function parameters and return values.

Predicate provides constraints over applicable types.

Function Instance provides a concrete implementation that operates according to the function contract.

The relationship is:

```text
TypeInfo
   |
   +---- Parameter Types
   |
   +---- Return Types
              |
        Function TypeInfo
              |
          Predicate
              |
       Function Instance
```

The type system defines the data semantics. The Function Model uses those semantics to define computational operations.

Function implementation details do not become part of the logical type identity.

## 9. Type System and Data Model

The data model relies on TypeInfo to interpret its contents.

```text
             TypeInfo
                |
       +--------+--------+
       |        |        |
     Value     Row     Array
```

The three representations share the same type foundation but have different data organization and access characteristics.

TypeInfo does not require them to share one physical layout.

For example:

- Value represents a single typed value.
- Row represents a structured record.
- Array represents a collection of values of a common type.

The Data Model defines how these representations work. The Type System defines the types they represent.

## 10. Type System Design Requirements

The TypeInfo model should satisfy the following requirements.

### 10.1 Language Independence

Type definitions must not depend on a particular programming language's native type system.

### 10.2 Runtime Availability

Type information must be available independently of the original compiler process.

### 10.3 Stable Identity

Type identity must be suitable for references across components and distributed environments.

### 10.4 Extensibility

New type categories and type-specific metadata should be introduced without requiring unrelated subsystems to redefine their type systems.

### 10.5 Semantic Consistency

A logical type must retain consistent meaning across compilation, runtime execution, and serialization.

### 10.6 Physical Independence

A logical type must not be tied to one physical storage layout or encoding.

### 10.7 Composability

Types must be composable into structured and composite definitions through explicit type relationships.

## 11. Summary

TypeInfo is the foundation of Shark's unified type system.

It establishes shared type identity and semantics across schemas, compilers, IR, data representations, functions, runtime execution, and serialization.

Logical types remain independent of physical storage and encoding.

Value, Row, and Array share TypeInfo without requiring identical physical layouts.

Predicate provides composable type constraints for compilation and function matching.

The central principle is:

**One shared type system, independent of programming languages, compiler representations, and physical data layouts.**


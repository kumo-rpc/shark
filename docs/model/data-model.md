# Shark Data Model

## 1. Overview

Shark defines a unified data model built around three fundamental data representations:

- **Value**: Represents a single value.
- **Row**: Represents a structured record.
- **Array**: Represents a collection of values of a common type.

These representations share the same TypeInfo system.

The Data Model provides a common way to represent and manipulate data across programming languages, data processing systems, AI computing, serialization, and runtime execution.

Its purpose is to establish a consistent data abstraction without requiring every application or infrastructure component to define its own data representation.

The Data Model is independent of a particular programming language, memory layout, physical encoding, or serialization format.

## 2. Design Principles

### 2.1 Shared Type Semantics

Every data representation is associated with TypeInfo.

TypeInfo defines the logical meaning and structure of the represented data.

Value, Row, and Array use the same type system rather than introducing independent type definitions.

### 2.2 Separation of Data Representation and Physical Layout

A logical data representation does not prescribe one universal memory layout.

The same logical data may have different physical layouts depending on its usage and execution requirements.

For example, an Array may use different physical encodings while retaining the same logical element type and data semantics.

### 2.3 Efficient Data Access

The Data Model must support both individual value access and large-scale data processing.

It should not require every data item to be represented as an independently allocated object.

In particular:

- Array must support efficient batch-oriented access.
- Row must support efficient structured field access.
- Value must provide a natural abstraction for individual typed values.

### 2.4 Composability

Value, Row, and Array should work together.

A value may represent a structured type, a Row may contain fields with composite types, and an Array may contain values whose types are themselves structured or composite.

This allows the same data model to represent nested and complex data.

## 3. TypeInfo and Data Representation

TypeInfo is the common type foundation of the Data Model.

It describes the logical type of data independently of how that data is physically represented.

The relationship is:

```text
                 TypeInfo
                    |
          +---------+---------+
          |         |         |
        Value      Row      Array
          |         |         |
          +---------+---------+
                    |
             Physical Layout
                    |
                Encoding
```

Value, Row, and Array are data representations.

Physical Layout determines how data is organized in memory or other storage.

Encoding determines how data is represented through a particular physical encoding strategy.

These concepts are related but must remain distinct.

## 4. Value

### 4.1 Definition

Value represents a single typed value.

It provides the fundamental abstraction for accessing and manipulating individual data items.

A Value is interpreted according to its associated TypeInfo.

Examples include:

- An integer.
- A floating-point number.
- A string.
- A timestamp.
- A UUID.
- An enumeration value.
- A structured value.
- A tensor value.

Value does not imply that every data item must be represented by a separately allocated runtime object.

It is a logical data abstraction, not a requirement for a particular object model or memory allocation strategy.

### 4.2 Type Association

A Value must be interpreted using its corresponding TypeInfo.

The type determines the meaning of the value and the operations that are valid for it.

The same physical representation may be used by different logical types.

For example, a timestamp may use an integer representation while retaining timestamp semantics.

### 4.3 Role

Value is useful for:

- Individual data access.
- Scalar function execution.
- Constant values.
- Function parameters and results.
- Field-level operations.
- Control and metadata values.

Value provides the scalar-level abstraction without defining the storage model for collections or records.

## 5. Row

### 5.1 Definition

Row represents a structured record.

Its structure is described by a Struct TypeInfo, which defines the fields and their associated types.

A Row provides access to multiple logically related fields as one record.

For example:

```text
User {
    id: INT64
    name: STRING
    age: INT32
    created_at: TIMESTAMP
}
```

A Row of this type represents one User record.

### 5.2 Field Access

Each field is interpreted according to its corresponding TypeInfo.

Field access is based on the structure described by the associated type metadata.

The Data Model must support structured field access without requiring the Row to be implemented as a collection of independently allocated Value objects.

### 5.3 Nested Structures

A field may itself have a structured or composite type.

This allows Rows to represent nested records and complex data structures.

The same TypeInfo relationships used by the type system describe these nested structures.

### 5.4 Role

Row is useful for:

- Structured records.
- Database records.
- RPC request and response objects.
- Structured application data.
- Record-oriented data exchange.
- Nested data representation.

Row provides the record-oriented abstraction within the common Data Model.

## 6. Array

### 6.1 Definition

Array represents a collection of values of a common type.

Its element type is described by TypeInfo.

Unlike Row, which represents a record containing fields of potentially different types, Array represents a collection organized around a common element type.

For example:

```text
Array<INT64>
Array<STRING>
Array<User>
Array<Tensor>
```

These examples describe logical element types, not a requirement that Array be implemented as a language-level generic container.

### 6.2 Dynamic Type Description

Array is a runtime data representation.

Its element type is determined through TypeInfo rather than requiring a separate statically generated Array implementation for every physical type.

This allows the same Array abstraction to support different element types.

The runtime can use type metadata to determine how elements are interpreted and accessed.

### 6.3 Batch-Oriented Data

Array is the primary data representation for batch-oriented computation.

It provides the foundation for:

- Vectorized function execution.
- Columnar data processing.
- Batch RPC.
- Analytical computation.
- Tensor collections.
- Large-scale data transformations.

Array avoids requiring a collection of independently allocated Value objects as its fundamental storage model.

Its physical implementation can use contiguous buffers, offsets, validity information, or other suitable layouts.

### 6.4 Nested and Composite Elements

Array elements are not restricted to primitive types.

An Array may contain structured or composite values when supported by the corresponding type and physical representation.

Examples include:

- Arrays of records.
- Arrays of strings.
- Arrays of tensors.
- Nested arrays.

The element semantics remain defined by TypeInfo.

### 6.5 Role

Array is the common collection abstraction for both general-purpose programming and data-intensive computation.

It connects scalar data semantics with batch-oriented execution.

## 7. Relationship Between Value, Row, and Array

Value, Row, and Array are complementary representations.

They are not three independent type systems, nor are they interchangeable storage containers.

| Representation | Meaning | Primary usage |
|---|---|---|
| Value | Single typed value | Scalar access and operations |
| Row | Structured record | Record-oriented data |
| Array | Collection of values of a common type | Batch and vectorized computation |

Their relationships can be summarized as follows:

```text
                  TypeInfo
                     |
          +----------+----------+
          |          |          |
        Value       Row       Array
          |          |          |
       Scalar     Record       Batch
          |          |          |
          +----------+----------+
                     |
               Computation
```

A Row can contain fields whose types are described by TypeInfo.

An Array can contain elements described by TypeInfo.

A Value can represent a scalar or a composite logical value.

The three representations provide different access and organization models over the same type foundation.

## 8. Tensor

### 8.1 Tensor as a Type

Tensor is a type described by TypeInfo.

It is not a fourth fundamental data representation alongside Value, Row, and Array.

Its type semantics may include:

- Element type.
- Shape.
- Rank.
- Tensor-specific metadata.

The type system describes these properties independently of the physical memory representation.

### 8.2 Tensor Within the Data Model

Tensor participates in the common Data Model.

It can be represented as:

- A Value containing a tensor.
- A field within a Row.
- An element type within an Array.

This allows AI-related data to coexist with ordinary structured and scalar data.

### 8.3 Tensor and Physical Layout

Tensor type semantics do not prescribe a single physical layout.

Its physical representation may depend on dimensions, element type, memory organization, device, and execution requirements.

These are physical and runtime concerns rather than reasons to introduce an independent foundational data representation.

## 9. Physical Data Layout

The Data Model defines logical data representations, while physical layouts determine how data is actually organized.

Different physical layouts may implement the same logical representation.

### 9.1 Value Layout

A Value may use an inline or referenced representation depending on its type and implementation requirements.

The logical Value abstraction does not require a universal fixed-size object layout.

### 9.2 Row Layout

A Row may be represented through different physical organizations.

Its logical field structure comes from Struct TypeInfo.

Physical implementation determines how fields are stored and accessed.

### 9.3 Array Layout

Array may use different physical layouts according to its element type and execution requirements.

Possible strategies include:

- Flat storage.
- Variable-width storage with offsets.
- Validity information.
- Nested layouts.
- Dictionary-based representations.
- Constant representations.

These are physical representation strategies, not separate logical Array types.

### 9.4 Layout Independence

Changing a physical layout must not change the logical meaning of the represented data.

Different implementations may use different memory organizations while preserving the same TypeInfo and data semantics.

## 10. Array Encoding

Array Encoding describes how Array data is physically represented.

It is distinct from the logical Array abstraction.

Possible encoding strategies include:

| Encoding | Purpose |
|---|---|
| Flat | Direct element storage |
| Dictionary | Represent values through dictionary references |
| Constant | Represent repeated values compactly |
| Bitmap | Represent validity or bit-oriented information |
| Offsets | Represent variable-width or nested data |
| Nested | Represent composite and hierarchical data |

These strategies are implementation mechanisms.

They do not introduce independent logical types or change the semantic identity of Array.

### 10.1 Encoding and Execution

Execution implementations may operate on different physical encodings.

Function semantics should not be tied unnecessarily to one particular encoding.

Runtime can select or adapt execution strategies according to the available data representation and function implementation.

### 10.2 Encoding and Serialization

An in-memory Array encoding is not necessarily identical to its serialized representation.

Serialization defines how data is encoded for storage or exchange.

A receiving system reconstructs the logical Array and may choose a different physical layout.

## 11. Data Model and Function Execution

The Data Model provides the input and output representations used by Shark functions.

Function semantics are defined separately through Function TypeInfo.

Functions may operate on different data representations according to their signatures and implementations.

### 11.1 Scalar Execution

Scalar execution operates on individual values.

Value provides the natural data abstraction for this execution form.

### 11.2 Array Execution

Array execution operates on batches of values.

It provides the foundation for vectorized and columnar computation.

A function may have an Array-oriented implementation that processes multiple elements efficiently.

### 11.3 Scalar Fallback

When an Array-oriented implementation is unavailable, Runtime may use a scalar implementation to process individual elements and construct an Array result.

This preserves the logical function semantics while allowing different execution strategies.

Scalar fallback should avoid requiring large collections of long-lived Value objects.

### 11.4 Execution Independence

Function semantics should remain independent of the physical encoding of their input Arrays.

The implementation may support particular layouts or use an adaptation mechanism, but the logical operation remains the same.

## 12. Data Model and Serialization

Serialization operates on the logical data model and its type metadata.

It must distinguish between:

- The logical type.
- The data representation.
- The physical memory layout.
- The external serialization format.

Value, Row, and Array can all participate in serialization.

Array serialization is particularly important for batch-oriented data exchange.

The receiver uses the corresponding type metadata to reconstruct the logical data and may choose a physical layout suitable for its own execution environment.

The sender and receiver do not need identical in-memory representations.

## 13. Data Model and RPC

Shark supports different data representations for different communication requirements.

### 13.1 Value and Row

Value and Row are suitable for individual values and structured request or response data.

### 13.2 Array

Array is suitable for batch-oriented communication.

It allows RPC interfaces to exchange collections of typed data without requiring every element to be independently serialized as an object.

### 13.3 Transport Independence

The logical data representation is independent of the transport mechanism.

RPC and transport layers handle communication, while Serialization handles data encoding and reconstruction.

## 14. Design Requirements

The Data Model should satisfy the following requirements.

### 14.1 Unified Type Foundation

Value, Row, and Array must share the TypeInfo system.

### 14.2 Distinct Data Representations

Value, Row, and Array must retain their distinct semantics and access characteristics.

### 14.3 Efficient Batch Processing

Array must support efficient batch-oriented and vectorized computation without requiring per-element object allocation as its fundamental representation.

### 14.4 Structured Data Access

Row must support structured field access based on Struct TypeInfo.

### 14.5 Composite Type Support

The model must support nested and composite data through TypeInfo relationships.

### 14.6 Physical Layout Independence

Logical data semantics must not depend on a single physical memory layout.

### 14.7 Encoding Independence

Array semantics must remain independent of a particular physical encoding strategy.

### 14.8 Cross-System Interoperability

The same logical data model must be usable across compilers, runtimes, serialization systems, and application environments.

## 15. Summary

Shark's Data Model consists of three fundamental data representations:

- Value for individual typed values.
- Row for structured records.
- Array for collections of values of a common type.

All three share TypeInfo and provide complementary ways to organize and access data.

Tensor is a type described by TypeInfo and participates in the same model.

Physical layouts and Array encodings are implementation concerns separate from logical data semantics.

The central principle is:

**One unified type foundation, three complementary data representations, and multiple physical implementations.**


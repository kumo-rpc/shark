# Shark Serialization Model

## 1. Overview

Shark Serialization defines how Shark data and type information are encoded, decoded, exchanged, and persisted.

It provides a common serialization foundation for applications, runtime systems, distributed communication, and external data integration.

Serialization is based on the shared Shark TypeInfo and Data Model.

Its primary responsibilities include:

- Encoding and decoding typed data.
- Preserving logical type information.
- Supporting Value, Row, and Array representations.
- Providing interoperable data exchange formats.
- Supporting structured and nested data.
- Enabling data exchange across processes and distributed systems.
- Separating logical data semantics from physical representation and wire encoding.

Serialization is not responsible for defining logical types, computational semantics, or runtime execution behavior.

Those responsibilities belong to the Type System, Data Model, Function Model, and Runtime.

## 2. Serialization Design Principles

### 2.1 Type-Driven Serialization

Serialization must be driven by TypeInfo.

TypeInfo describes the logical structure and semantics of data. The serializer uses this information to interpret values and produce the corresponding encoded representation.

The serialization layer should not independently redefine the meaning of logical types.

### 2.2 Separate Semantics from Encoding

Logical types and serialized representations are different concepts.

For example, an integer is a logical type. Its in-memory representation, binary encoding, and JSON representation may differ.

The same logical type can have multiple valid serialized representations.

### 2.3 Separate Runtime Layout from Wire Format

Runtime data layout is optimized for computation and memory access.

Wire formats are designed for data exchange, persistence, and interoperability.

A runtime Array may use a columnar or encoded representation, while its serialized form may use a different layout.

Serialization must not assume that runtime memory can always be transmitted directly.

### 2.4 Preserve Type Information

Serialized data must preserve or provide access to the type information required to interpret the data correctly.

This may be achieved through embedded metadata, an external schema reference, or another explicitly defined mechanism.

The exact mechanism depends on the serialization format and use case.

### 2.5 Support Multiple Formats

Shark should support multiple serialization formats through a common type-driven serialization model.

Different formats may optimize for interoperability, compactness, readability, or execution-oriented data exchange.

No single external format needs to serve every use case.

## 3. Serialization Layers

Shark distinguishes four related layers.

### 3.1 Logical Type

The logical type defines what the data means.

It is described by TypeInfo.

Examples include:

- Boolean.
- Integer.
- Floating-point.
- String.
- Binary.
- Enum.
- Timestamp.
- UUID.
- Struct.
- Array.
- Tensor.

Logical type semantics remain independent of serialization details.

### 3.2 Runtime Data Representation

Runtime represents data using Value, Row, and Array.

These are the fundamental data abstractions of Shark.

They describe how data is organized and accessed during execution.

They do not prescribe a particular external serialization format.

### 3.3 Physical Encoding

Physical encoding determines how data is represented in memory or in an encoding-oriented data structure.

Examples include:

- Flat encoding.
- Dictionary encoding.
- Constant encoding.
- Bitmap encoding.
- Offsets-based encoding.
- Nested encoding.

These techniques may be used by Array and other runtime data representations.

An encoding is not a new logical type.

### 3.4 Serialization Format

A serialization format defines how data is encoded for external consumption.

It may specify:

- Field representation.
- Type representation.
- Binary layout.
- Length encoding.
- Nested structure encoding.
- Optional metadata.
- Compatibility rules.

A serialization format may be designed for a particular protocol or storage environment.

## 4. Serialization Model

### 4.1 TypeInfo as the Source of Type Semantics

The serializer uses TypeInfo to understand the logical structure of data.

For a primitive type, it determines the corresponding scalar representation.

For a structured type, it determines the field definitions and their types.

For a composite type, it determines the nested type relationships.

The serializer should not rely exclusively on generated language classes to discover the logical structure of data.

### 4.2 Data Traversal

Serialization operates on the data representation and its associated TypeInfo.

The serialization process must be able to traverse:

- Individual Values.
- Row fields.
- Array elements.
- Nested structured data.
- Composite data.

The traversal mechanism should be driven by type metadata and the capabilities of the data representation.

### 4.3 Serializer-Driven Processing

Serialization should be an active operation performed by the Serializer.

Generated objects and runtime data representations provide data and type information.

The Serializer controls encoding and decoding according to the selected format.

This separates serialization algorithms from generated object implementations.

Generated objects should not become the primary owners of format-specific encoding logic.

### 4.4 Generated Code and Metadata

Generated code may provide efficient access to structured data.

It may also expose metadata required by runtime and serialization operations.

However, the generated data object and the Serializer have different responsibilities:

- Generated code provides data access and structural information.
- TypeInfo describes logical type semantics.
- Serializer implements format-specific encoding and decoding.

This allows multiple serialization formats to operate over the same data model without duplicating format logic in every generated type.

## 5. Value Serialization

Value serialization encodes an individual logical value according to its TypeInfo.

The serializer determines the appropriate representation for the value.

Examples include:

- Boolean values.
- Integer values.
- Floating-point values.
- Strings.
- Binary data.
- Enumerations.
- Timestamps.
- UUIDs.

The external representation may differ by serialization format.

For example, a timestamp may be represented as an integer in a binary format and as a formatted string in a text-oriented format.

The format must define how the logical value is reconstructed without changing its semantics.

## 6. Row Serialization

Row represents a structured record described by Struct TypeInfo.

Row serialization processes its fields according to the corresponding field definitions.

The serializer must preserve the relationship between:

- Field identity.
- Field name.
- Field type.
- Field value.
- Field ordering, where required by the format.

The external representation of a Row depends on the selected serialization format.

For example, a text-oriented format may represent a Row as an object with named fields, while a binary format may encode fields using tags or another structured representation.

The logical structure remains the same regardless of the external format.

## 7. Array Serialization

Array represents a collection of values sharing a common element type.

Array serialization must preserve:

- Element type information.
- Element count.
- Element ordering.
- Element values.
- Required structural metadata.

### 7.1 Batch-Oriented Encoding

Array serialization should support batch-oriented processing.

It should not require every element to be materialized as an independent Value object before encoding.

The serializer should operate efficiently over the Array data representation.

### 7.2 Array and Physical Encoding

An Array may use different physical encodings.

For example:

- Flat encoding stores values in a direct representation.
- Dictionary encoding stores unique values and references.
- Constant encoding represents repeated values compactly.
- Bitmap encoding stores compact Boolean or validity information.
- Offsets-based encoding represents variable-length or nested data.

These encodings describe physical representation strategies.

They do not change the logical Array type.

### 7.3 Encoding Conversion

The runtime representation and serialized representation do not need to use the same encoding.

Serialization may preserve an existing encoding when the target format supports it.

Otherwise, it may convert the data into a representation supported by the target format.

Such conversion is an encoding decision, not a change to the logical type.

## 8. Structured and Nested Data

Shark supports structured and composite data through TypeInfo.

Serialization must support recursive type interpretation.

Examples include:

- Struct fields containing primitive values.
- Struct fields containing other structs.
- Arrays containing structured elements.
- Nested arrays.
- Composite values containing multiple logical types.

The serialization format determines how these structures are represented externally.

The logical structure is defined by TypeInfo.

## 9. Binary Serialization

Binary serialization provides compact and efficient representations for data exchange and persistence.

A binary format may define:

- Type identifiers.
- Field identifiers.
- Wire types.
- Length-delimited values.
- Nested message boundaries.
- Optional metadata.
- Compatibility and evolution rules.

The exact wire representation belongs to the specific binary serialization format.

A binary format should not be confused with runtime memory layout.

### 9.1 Wire Representation

Wire representation defines the byte-level structure consumed by a decoder.

It is independent of the in-memory layout of generated objects.

A decoder reconstructs the logical data representation using the available type information and wire metadata.

### 9.2 Compatibility

Binary formats must define compatibility behavior when schemas evolve.

Relevant concerns include:

- Field addition.
- Field removal.
- Field identity.
- Type changes.
- Unknown fields.
- Missing fields.
- Version compatibility.

These rules are format-specific and must be documented explicitly.

### 9.3 Runtime Independence

Binary serialization should not require a receiver to share the sender's process memory layout, pointer values, allocator, or implementation-specific object representation.

Only explicitly defined serialized data and metadata are part of the wire contract.

## 10. Text Serialization

Text serialization provides readable representations of Shark data.

It is useful for:

- Configuration.
- Debugging.
- Interoperability.
- Human inspection.
- External data integration.

Text formats may represent structured values using field names and textual scalar representations.

The format must define how logical types are represented and reconstructed.

Examples include:

- JSON.
- TOML.
- Other text-oriented formats.

Text serialization is not necessarily suitable for every data type or high-throughput exchange scenario.

The serializer must define how types that have no direct native representation in a particular text format are encoded.

## 11. Serialization and Deserialization

Serialization and deserialization are complementary operations.

### 11.1 Serialization

Serialization converts typed runtime data into the selected external representation.

The process uses TypeInfo to interpret the data and applies the encoding rules of the selected format.

### 11.2 Deserialization

Deserialization reconstructs typed data from an external representation.

It must interpret the encoded structure and associate the reconstructed data with the appropriate TypeInfo.

### 11.3 Field-Level Operations

Serialization systems may support operations on individual fields or selected portions of structured data.

Such operations should reuse the same type and format semantics as complete serialization.

Field-level access must not introduce an incompatible interpretation of the underlying data.

### 11.4 Validation

Deserialization must validate that the input representation is compatible with the expected type information and format rules.

The exact validation policy depends on the format and its compatibility model.

## 12. Serialization and Distributed Systems

Serialization provides the data exchange foundation for distributed Shark systems.

Distributed nodes may have different:

- Process memory layouts.
- Runtime implementations.
- Hardware architectures.
- Local allocators.
- Execution environments.

Serialization provides an explicit representation that can cross these boundaries.

### 12.1 Data Exchange

Value, Row, and Array may be serialized for transfer between processes or nodes.

Array serialization is particularly relevant to batch-oriented data exchange.

### 12.2 Type Compatibility

Distributed systems must ensure that the receiving side can interpret the serialized data using compatible TypeInfo.

Type identity and schema compatibility are therefore important to distributed data exchange.

### 12.3 Function Metadata

Function TypeInfo may be exchanged as metadata when required by distributed execution.

A Function Instance is different: local function pointers, dynamic library handles, device contexts, and other process-specific resources are not ordinary serialized data.

Distributed execution must resolve an appropriate local implementation rather than attempting to transfer such resources as executable state.

## 13. Serialization and Runtime

Serialization and Runtime have distinct responsibilities.

Runtime manages and executes data representations.

Serialization converts those representations into external formats.

Their relationship can be summarized as:

```text
            TypeInfo
               |
       +-------+-------+
       |               |
   Data Runtime    Serializer
       |               |
 Value / Row / Array   |
       |               |
       +-------+-------+
               |
        Encoded Data
```

Runtime may invoke serialization when data needs to be exchanged or persisted.

Serialization must not become the owner of runtime execution semantics.

Likewise, Runtime must not assume that an external serialized representation is identical to its internal data layout.

## 14. Serialization and Compiler

The compiler produces type metadata and generated code that may be used by serialization.

The compiler is responsible for describing and generating data structures.

The serialization system is responsible for encoding and decoding data.

The relationship is:

- Compiler defines and generates schema-related artifacts.
- TypeInfo provides the logical type contract.
- Generated code provides efficient data access where applicable.
- Serializer performs format-specific processing.

This separation allows serialization formats to evolve independently of the compiler's generated object model.

## 15. Serialization Requirements

The Serialization Model should satisfy the following requirements:

1. Use the shared Shark TypeInfo system.
2. Support Value, Row, and Array.
3. Preserve logical type semantics.
4. Separate logical types from physical encoding.
5. Separate runtime memory layout from external wire formats.
6. Support structured and nested data.
7. Support binary and text serialization formats.
8. Support serializer-driven encoding and decoding.
9. Avoid making generated objects the primary owners of serialization algorithms.
10. Support batch-oriented Array processing.
11. Define compatibility rules for each serialization format.
12. Support data exchange across process and runtime boundaries.
13. Keep local Function Instance resources separate from portable metadata.

## 16. Summary

Shark Serialization provides a type-driven mechanism for converting runtime data into external representations and reconstructing typed data from those representations.

It operates on the common Data Model and uses TypeInfo as the source of logical type semantics.

The central separation is:

- TypeInfo defines what data means.
- Value, Row, and Array define how data is represented logically.
- Physical encoding defines how data is organized in memory or encoded structures.
- Serialization formats define how data is exchanged or persisted.

**One logical data model, multiple physical encodings, and multiple interoperable serialization formats.**

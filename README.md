# Shark

[中文版](./README_CN.md)

**A Universal Data & Compute Infrastructure**

Shark is an infrastructure project focused on unifying data models, type semantics, function definitions, and computation execution.

It aims to provide a common foundation for traditional programming, large-scale data processing, AI computing, and multimodal applications.

Rather than building separate data and execution abstractions for each domain, Shark establishes a shared semantic model that can be reused across different programming paradigms and execution environments.

## Overview

Modern software systems use different abstractions for representing and processing data:

- Traditional programming uses language-specific types and objects.
- Data processing systems use schemas, records, columns, and vectorized operators.
- AI frameworks use tensors and computational operations.
- Multimodal applications use domain-specific data representations and processing functions.
- AI agents interact with tools and services through function interfaces.

Although these systems operate on different kinds of data, many of their underlying requirements are closely related.

Shark explores a unified foundation for these requirements through a shared Data & Compute Model.

### Core Model

The Shark model is built around several fundamental concepts:

| Component | Responsibility |
|---|---|
| TypeInfo | Shared type definitions and logical type semantics |
| Value / Row / Array | Fundamental data representations |
| Function TypeInfo | Logical function definitions and signatures |
| Function Instance | Concrete function implementations |
| Servlet | Grouping of related functions and operators |
| Typed IR | Typed representation of computational expressions |
| Runtime | Function dispatch, data access, and computation execution |
| Serialization | Type-driven data encoding and decoding |

These components are designed to work together while maintaining clear boundaries between semantics, representations, implementations, and execution.

### Design Principles

- **Model First** — Establish shared semantic contracts before building higher-level capabilities.
- **Semantic Consistency** — Preserve type and function semantics across different systems.
- **Separation of Concerns** — Keep logical definitions independent of physical layouts and execution implementations.
- **Composability** — Build complex capabilities from reusable types, data representations, and functions.
- **Execution Independence** — Allow the same logical operation to have multiple implementations.
- **Extensibility** — Support different programming languages, hardware backends, and application domains.

## Application Domains

Shark is designed to provide a common foundation for several application domains.

### Traditional Programming

Provide reusable schema definitions, type metadata, data access, and serialization interfaces.

### Data Processing

Support structured data, Array-oriented computation, and reusable functions that can integrate with data processing engines.

### AI Computing

Represent tensors and related data through the common type system, while integrating with existing AI frameworks and execution backends.

### Multimodal Computing

Provide type-aware data representations and function interfaces for image, audio, document, and other modalities.

### AI Agents

Expose typed functions and computational expressions that can be discovered, composed, validated, and executed through the common model.

These are the project's application directions. They do not imply that every capability is already implemented.

## Documentation

The technical documentation is organized by architecture and subsystem responsibility.

Start with the following documents:

| Document | Description |
|---|---|
| [Vision](docs/vision.md) | Project vision, positioning, and design principles |
| [Architecture](docs/architecture.md) | Overall system architecture and component boundaries |
| [Type System](docs/model/type-system.md) | TypeInfo, logical types, physical types, and predicates |
| [Data Model](docs/model/data-model.md) | Value, Row, Array, and data representations |
| [Function Model](docs/model/function-model.md) | Function TypeInfo, Function Instance, and Servlet |
| [Compiler](docs/compiler.md) | Schema compilation, semantic analysis, Typed IR, and code generation |
| [Execution Model](docs/runtime/execution-model.md) | Runtime architecture and execution responsibilities |
| [Serialization](docs/serialization.md) | Type-driven serialization and data exchange |
| [Applications](docs/application.md) | Application domains and integration directions |
| [Implementation Guide](docs/development/implementation.md) | Engineering principles and implementation boundaries |
| [Roadmap](docs/development/roadmap.md) | Development phases and acceptance criteria |

See [Documentation Index](docs/README.md) for the complete documentation structure.

## Build

This project uses CMake presets.

Three dependency channels are supported:

| Channel | Presets | Dependency Resolution |
|---|---|---|
| System | `default`, `test`, `test-bm`, `all` | CMake `find_package` |
| CPM | `cpm`, `cpm-test`, `cpm-test-bm`, `cpm-all` | `KMCMAKE_USE_CPM=ON` |
| vcpkg | `vcpkg`, `vcpkg-test`, `vcpkg-test-bm`, `vcpkg-all` | Requires `VCPKG_ROOT` |

Dependency channels are selected explicitly through presets. The build does not automatically switch between them.

### Build Presets

- Unsuffixed preset names use Ninja and build in `build/`.
- Preset names ending in `-make` use Unix Makefiles and build in `build-make/`.
- `default` and `default-make` set no cache variables.
- Unsuffixed `cpm` and `vcpkg` presets build libraries only.
- Test and benchmark targets are selected through the corresponding presets.

### 1. Requirements

- Linux (Ubuntu 20.04+ / CentOS 7+ recommended), macOS, or Windows.
- CMake >= 3.31.
- GCC >= 9.4, Clang >= 12, or MSVC (Visual Studio 2022+).
- Ninja on `PATH` for default presets.
- `VCPKG_ROOT` when using vcpkg presets.

### 2. Configure Dependencies

Choose one dependency channel.

**System packages**

Use CMake `find_package` through the dependency configuration in `cmake/*_deps.cmake`.

```bash
cmake --preset=default
```

**CPM**

Configure dependencies in the relevant `cmake/*_cpm.cmake` files.

```bash
cmake --preset=cpm
```

**vcpkg**

Set `VCPKG_ROOT` and configure the project's `vcpkg.json` if using manifest mode.

```bash
export VCPKG_ROOT=/path/to/vcpkg
cmake --preset=vcpkg
```

### 3. Build

Run commands from the project root.

**Ninja**

```bash
cmake --preset=default
cmake --build build --parallel
```

**Unix Makefiles**

```bash
cmake --preset=default-make
cmake --build build-make --parallel
```

Other available configurations include:

```bash
# System dependencies
cmake --preset=test
cmake --preset=test-bm
cmake --preset=all

# CPM
cmake --preset=cpm-test
cmake --preset=cpm-test-bm
cmake --preset=cpm-all

# vcpkg
cmake --preset=vcpkg-test
cmake --preset=vcpkg-test-bm
cmake --preset=vcpkg-all
```

### 4. Run Tests

Run tests from the project root.

```bash
ctest --test-dir build
```

For Unix Makefiles:

```bash
ctest --test-dir build-make
```

### Build Notes

- Presets are defined in the root `CMakePresets.json`.
- When using system packages, ensure that CMake can locate all required dependencies through `find_package`.
- When using CPM, review the dependency configuration under `cmake/`.
- When using vcpkg, ensure `VCPKG_ROOT` points to a valid vcpkg installation.

## Project Status

Shark is under active development.

The project already has compiler, schema processing, C++ code generation, runtime, and serialization foundations.

The broader Data & Compute Model and its execution capabilities are being developed incrementally.

Refer to the [Implementation Guide](docs/development/implementation.md) and [Development Roadmap](docs/development/roadmap.md) for implementation status and planned development phases.

## License

See [LICENSE](./LICENSE) for license information.
# Redefining Software Development: From Code Production to Outcome Delivery

## 1. The Essence of Software Development: Delivering Results

### 1.1 Software Is a Means, Not an End

What is the ultimate purpose of software development?

We write programs, design architectures, build frameworks, implement algorithms, deploy services, and operate infrastructure. These activities constitute the engineering process, but none of them is the ultimate objective.

The purpose of software development is to deliver results.

A search system exists to provide relevant information in response to user intent. A storage system exists to preserve and provide data reliably. A CDN exists to deliver content efficiently. A data processing system exists to transform information into useful results.

The software itself is a means through which these results are produced.

This distinction may appear obvious, but it has profound implications for how software systems should be designed and developed.

Traditional software engineering often organizes work around implementation:

- Requirements are translated into technical designs.
- Technical designs are decomposed into modules.
- Modules are expressed through interfaces and data structures.
- Interfaces are implemented using programming languages.
- Implementations are assembled into executable systems.
- Tests are written to verify the resulting behavior.

This process places implementation at the center of development.

The final result is expected to emerge from a sequence of increasingly concrete technical decisions. As a consequence, developers spend a substantial amount of time translating business objectives into implementation details and maintaining the mechanisms required to realize them.

The more complex the system becomes, the more effort is spent managing this translation process.

The problem is not that implementation is unnecessary. Implementation is essential. The problem is that implementation has gradually become the primary object of development, while the result it is supposed to produce has become increasingly distant from the daily engineering process.

We should reverse this relationship.

**The result should be the organizing principle of software development. Implementation should serve the result, not define the purpose of development.**

### 1.2 What Does It Mean to Deliver a Result?

A result is not simply a successful function call or a process that terminates without errors.

A meaningful software result must satisfy an intended objective under a set of constraints.

These constraints may include:

- Functional correctness.
- Data integrity.
- Performance requirements.
- Availability and reliability.
- Resource consumption.
- Business rules.
- Quality and relevance.
- Security and compliance.

Different systems have different definitions of success.

For a search system, returning documents is insufficient. The results must be relevant, sufficiently comprehensive, and delivered within acceptable latency constraints.

For a storage system, accepting writes is insufficient. Data must remain accessible and satisfy the required consistency and durability properties.

For a CDN, serving a response is insufficient. The content must be delivered correctly, efficiently, and reliably under changing network and traffic conditions.

For offline processing, completing a batch job is insufficient. The output must satisfy the expected data and business semantics.

These examples reveal a common structure:

1. There is an intended result.
2. There are constraints governing acceptable results.
3. There is data that the system operates on.
4. There are computations that transform or interpret that data.
5. There is an execution mechanism that produces the result.
6. There is a verification process that determines whether the result meets the objective.

This structure is more fundamental than any particular programming language, framework, or application architecture.

It suggests that software development should be organized around the relationship between objectives, data, computation, execution, and verification.

### 1.3 From Implementation-Centered Development to Outcome-Oriented Development

An implementation-centered process can be represented as:

```text
Requirements
    |
    v
Technical Design
    |
    v
Module Decomposition
    |
    v
Interfaces and Data Structures
    |
    v
Code Implementation
    |
    v
Integration and Testing
    |
    v
Deployment
    |
    v
Result
```

The desired direction is:

```text
Outcome
    |
    v
Constraints and Semantics
    |
    v
Data and Capabilities
    |
    v
Logical Expression
    |
    v
Execution Strategy
    |
    v
Runtime Execution
    |
    v
Result Verification
    |
    +------> Feedback and Refinement
```

This is not merely a change in development workflow.

It changes the primary object around which software systems are organized.

Instead of treating source code as the central representation of a solution, we move toward explicit, machine-understandable descriptions of the data, operations, constraints, and computations required to produce a result.

The implementation remains important, but it becomes replaceable and optimizable behind a stable logical description.

This is the foundation of outcome-oriented software development.

---

## 2. From Objectives to Expressions: Changing the Object of Development

### 2.1 Objectives Must Become Formalizable

A business objective usually begins as a description of what someone wants.

For example:

"Find high-quality documents relevant to this query."

This statement communicates an objective, but it is not yet an executable specification.

To produce a result, the system must interpret the objective and establish its operational meaning.

It needs to understand:

- What constitutes a document.
- How documents are represented.
- What the query means.
- Which retrieval operations are available.
- How relevance is evaluated.
- Which constraints govern execution.
- How the final results are ranked and returned.

The objective must therefore be transformed into a formal representation that a system can process.

This transformation is one of the most important steps in software development.

The challenge is to make the representation sufficiently expressive to describe the intended computation, sufficiently precise to validate its meaning, and sufficiently independent of implementation to allow different execution strategies.

### 2.2 Separating Logical Expression from Implementation

Declarative programming provides an important example of this separation.

In imperative programming, developers commonly describe how to perform an operation through explicit control flow and implementation steps.

In declarative programming, developers describe what result or logical relationship is required, leaving the system to determine how to produce it.

SQL demonstrates this distinction.

A query such as:

```sql
SELECT title, score
FROM documents
WHERE score > 0.8
ORDER BY score DESC
LIMIT 100;
```

describes a logical result without requiring the developer to implement every scanning, filtering, sorting, and retrieval mechanism.

The execution engine determines how the expression is executed.

This separation is powerful because it allows the same logical expression to have different physical implementations.

The system can choose different access paths, algorithms, execution orders, and resource strategies without changing the intended result.

However, SQL primarily addresses relational data and relational computation.

The broader question is:

**Can we establish a general computational expression model that allows different application domains to describe, compose, transform, validate, and execute their own logic while sharing common underlying infrastructure?**

This is a much larger objective than introducing another query language.

### 2.3 Expressions as First-Class Development Objects

An expression is more than a piece of syntax.

A useful computational expression must have:

- Defined inputs and outputs.
- Explicit type semantics.
- Well-defined operations.
- Composable dependencies.
- Validatable constraints.
- Transformable logical structure.
- An execution interpretation.

Once these properties exist, expressions become objects that can be analyzed and manipulated independently of their eventual implementation.

They can be inspected, validated, optimized, compared, transformed, and executed.

This creates a new development possibility.

Instead of always translating a business objective directly into source code, we can construct a logical expression representing the required computation and let the underlying system determine how to execute it.

This is the conceptual foundation of intermediate representations, declarative computation, and the expression-oriented architecture explored in Kumo Search.

---

## 3. Why Search Is the Entry Point

A general software development methodology must be tested against real engineering complexity.

It cannot be established merely through abstract models or elegant interfaces.

The choice of search as the initial engineering domain is deliberate.

Search systems combine several demanding characteristics:

- High performance requirements.
- Significant architectural and computational complexity.
- Multiple data sources and execution mechanisms.
- Result uncertainty and quality evaluation.
- Continuous optimization under real workloads.

These characteristics make search a particularly valuable environment for testing a new approach to system construction.

### 3.1 Performance Requirements

A large-scale online search system must process substantial data volumes and serve requests under strict latency and resource constraints.

The same logical operation may have multiple possible implementations.

For example:

- Different index structures.
- Different retrieval algorithms.
- Different execution locations.
- Different data access strategies.
- Scalar and vectorized computation.
- CPU-specific optimizations.
- Distributed and local execution.

If logical operations are tightly coupled to their implementations, improving performance becomes increasingly difficult.

A change in an algorithm may require changes across multiple components. A new execution strategy may require a different interface. Different backends may gradually develop inconsistent semantics.

A system that separates logical expression from implementation has a better foundation for handling these changes.

The expression defines what computation is required.

The execution system determines how to perform it.

This does not automatically solve performance problems, but it creates the architectural conditions under which different implementations can be introduced, evaluated, and selected without redefining the logical operation itself.

### 3.2 Architectural Complexity

Search is not a single algorithm.

It is a composition of many computational activities:

- Data ingestion.
- Content processing.
- Index construction.
- Candidate retrieval.
- Vector search.
- Filtering.
- Ranking.
- Aggregation.
- Result fusion.
- Response construction.

Each capability may have its own data requirements, algorithms, and execution constraints.

When these capabilities are developed as independent modules with independent data definitions and interfaces, system complexity increases.

The cost is not limited to implementing each module. It also includes maintaining the relationships between modules.

A unified expression model offers another approach.

Instead of organizing the system exclusively around independently implemented components, computational capabilities can be represented as operators and composed into logical expressions.

The system can then reason about the composition as a whole.

This creates opportunities for validation, optimization, execution planning, and reuse.

### 3.3 Result Uncertainty

Search introduces a challenge that is particularly important to outcome-oriented development.

A search request may execute successfully and still produce a poor result.

A query can be syntactically valid, all operators can execute without errors, and the system can meet its latency target while the returned documents remain insufficiently relevant.

This distinguishes execution correctness from result quality.

Search systems must evaluate more than whether a computation ran successfully.

They must also evaluate whether the computation produced the intended outcome.

Relevant dimensions include:

- Recall quality.
- Ranking quality.
- Relevance.
- Result coverage.
- Latency.
- Resource consumption.
- Business-level effectiveness.

This requires a feedback loop between logical expressions, execution, and result evaluation.

Different expressions can produce different results. Different execution strategies can have different performance characteristics. Different ranking functions can change relevance.

The system must therefore support both execution and evaluation.

This is one of the reasons search is an especially valuable starting point for a result-oriented development methodology.

### 3.4 Search as an Engineering Testbed

Search combines the demands of performance, architectural complexity, uncertain results, and continuous evaluation.

A system developed in this environment must address several fundamental questions:

- Can complex business logic be expressed independently of its implementation?
- Can computational capabilities be composed through stable contracts?
- Can multiple implementations provide the same logical operation?
- Can the system optimize expressions without changing their semantics?
- Can execution be selected according to performance and resource constraints?
- Can results be evaluated and used to refine the expression?

These questions are not exclusive to search.

They appear in storage, content processing, offline computation, data infrastructure, and many other software domains.

Search therefore provides a demanding engineering environment in which to develop and validate a more general methodology.

---

## 4. Kumo Search: From SQL to a Computational Expression Space

### 4.1 Why Use SQL IR to Organize Search?

Kumo Search provides the practical starting point for this architectural evolution.

The central idea was to use SQL IR as a way to organize search computation.

This is important because search involves many operations that can be understood as composable data transformations.

A search workflow can involve:

1. Obtaining candidate data.
2. Retrieving candidates through different mechanisms.
3. Applying filters.
4. Computing relevance scores.
5. Combining candidate sets.
6. Ranking results.
7. Aggregating and constructing the final response.

These operations are not fundamentally unrelated procedures.

They are computational operations over data, with defined inputs, outputs, and semantics.

Representing them through an intermediate representation makes it possible to describe the overall computation independently of the concrete algorithms used by individual operators.

### 4.2 SQL IR Is More Than a SQL Syntax Tree

A SQL parser produces a syntax representation.

A conventional SQL IR may go further by representing resolved relational operations and their relationships.

But the role of SQL IR in Kumo Search is more significant than merely preserving SQL syntax or translating SQL statements into another format.

It becomes a computational expression space.

Within this space, the system can represent:

- Which operations need to be performed.
- How operations depend on each other.
- How data flows between operations.
- Which functions are invoked.
- Which constraints apply.
- How expressions can be transformed.
- How the resulting computation can be executed.

This distinction matters.

An expression representation is valuable not because it replaces one syntax with another, but because it makes computation explicit and manipulable.

Once computation is represented in this way, the system can reason about the complete logical operation rather than treating each implementation as an isolated piece of code.

### 4.3 Search Capabilities Become Composable Operators

The next step is to represent search capabilities through operators.

Examples include:

- Retrieval operators.
- Vector search operators.
- Filtering operators.
- Scoring operators.
- Ranking operators.
- Aggregation operators.
- Data transformation operators.

Each operator represents a logical capability.

Its implementation may vary according to the underlying algorithm, execution environment, and available resources.

For example, a retrieval operation may have multiple implementations using different index structures or execution backends.

The logical operation should not need to change merely because its implementation changes.

This is the distinction between an operator's semantics and its execution implementation.

It is also the foundation for composing larger computations from smaller capabilities.

### 4.4 From Isolated Components to Logical Composition

In an implementation-centered architecture, a complex search workflow is often distributed across independently developed components.

The relationships between these components are maintained through specialized interfaces and application code.

An expression-oriented architecture provides another way to organize the system.

The overall search computation can be described as a composition of operators.

This enables the system to examine dependencies, transform the logical structure, and select execution strategies with a broader understanding of the computation.

It also creates a more natural place to introduce optimization.

Instead of optimizing only individual algorithms, the system can consider how the overall expression should be executed.

### 4.5 Multiple Execution Backends

A major benefit of separating logical expression from implementation is the possibility of using different execution backends.

Different computational operations may be performed by different systems or specialized implementations.

Kumo Search's architectural direction considers integration with existing infrastructure and computation systems, including technologies such as Spark, Hadoop, data warehouses, data lakes, Ceph, vector retrieval systems, and AI computing frameworks.

These systems do not become interchangeable simply because they can participate in a common expression.

They have different capabilities, data models, performance characteristics, and operational constraints.

The important idea is that a logical expression can be mapped to suitable implementations through explicit integration contracts.

The expression describes the computation.

The execution system determines which available capabilities can perform it.

This makes integration a matter of capability composition and execution selection rather than simply connecting isolated applications through bespoke interfaces.

### 4.6 From Code Search to Expression Search

This direction also has implications for AI-assisted development.

A conventional code-generation workflow looks like:

```text
Natural Language Requirement
          |
          v
      Code Generation
          |
          v
       Compilation
          |
          v
       Execution
          |
          v
    Result Evaluation
          |
          v
      Code Revision
```

An expression-oriented workflow can instead be organized as:

```text
Search Objective
       |
       v
Expression Construction
       |
       v
      SQL IR
       |
       v
Expression Validation
       |
       v
      Execution
       |
       v
   Result Evaluation
       |
       v
Expression Refinement
       |
       +------> Repeat
```

The important change is the object being manipulated.

Rather than requiring an AI system to understand and modify every detail of a complex implementation, it can work within an explicit expression space.

It can discover available operations, construct expressions, evaluate alternatives, and refine the computation according to observed results.

This is not simply code generation with a different output format.

It changes the relationship between objectives, logical computation, and implementation.

The expression becomes the primary object of exploration, while execution and evaluation provide the feedback required to improve the result.

---

## 5. Engineering Refinement Through Billion-Scale Online Search

### 5.1 Architecture Must Survive Real Constraints

An architectural idea is not validated merely because it can represent a computation.

It must also survive the operational requirements of a real system.

Kumo Search operates in the context of billion-scale online search. This scale and operating environment impose constraints that cannot be ignored by an expression model or an execution architecture.

The system must deal with:

- Large data volumes.
- Online request processing.
- High concurrency.
- Latency requirements.
- Index and storage management.
- Retrieval quality.
- Ranking quality.
- Resource utilization.
- Data updates.
- Failure handling.
- Operational stability.

The significance of this engineering context is not simply the amount of data.

It is the need to make a complex computational system continuously deliver useful results under multiple simultaneous constraints.

### 5.2 Logical Correctness Is Not Enough

An expression can be logically valid but operationally unsuitable.

It may produce correct results but consume excessive resources.

It may satisfy performance requirements but produce poor relevance.

It may work under one workload but fail under another.

This means that expression validation and execution optimization must consider more than syntax and type correctness.

A practical system needs several distinct forms of validation:

**Semantic validation**

Does the expression represent a meaningful and valid computation?

**Execution validation**

Can the available runtime implementations execute the expression correctly?

**Performance validation**

Does the execution satisfy latency and resource constraints?

**Result validation**

Does the produced output satisfy the intended quality requirements?

These dimensions are related but must not be confused.

A system that treats successful execution as proof of successful delivery is incomplete.

### 5.3 Optimization Must Preserve Meaning

Once computations are represented as expressions, the system gains the ability to transform them.

However, optimization introduces an important requirement:

The transformed expression must preserve the intended semantics.

An optimization that changes the meaning of the computation is not a valid optimization, even if it produces faster execution.

This requires a clear distinction between:

- Logical operators.
- Expression transformations.
- Physical execution strategies.
- Concrete implementations.

The logical expression establishes what must be computed.

Optimization determines how the expression can be reorganized or mapped to execution.

The Runtime invokes the selected implementations.

Verification determines whether the final behavior satisfies the required contracts.

This separation is essential for building an execution system that can evolve without making correctness dependent on a particular implementation.

### 5.4 Result Evaluation Becomes Part of the Development Loop

Search makes the distinction between execution and result quality particularly visible.

The system needs to measure whether different expressions and implementations improve the actual search outcome.

This creates an iterative process:

```text
Objective
    |
    v
Logical Expression
    |
    v
Optimization
    |
    v
Execution
    |
    v
Result Evaluation
    |
    v
Performance and Quality Analysis
    |
    v
Expression Refinement
    |
    +------> Repeat
```

The feedback loop is important because software development does not end when code compiles or a service starts.

The system must continue to be evaluated against the result it is expected to deliver.

### 5.5 What Search Practice Contributes

The engineering value of Kumo Search is the practical pressure it places on the architecture.

It requires the system to address the relationship between:

- Logical expressions.
- Data representations.
- Function semantics.
- Execution implementations.
- Optimization.
- Performance.
- Result evaluation.

These are not isolated concerns.

They must work together in a real system.

Through this process, it becomes increasingly clear that some of the capabilities initially developed within the search domain are not inherently search-specific.

They are common requirements of computational systems.

This observation leads to the next step: extracting reusable foundations from the domain-specific expression model.

---

## 6. From Search to Multiple Domains: Parallel Evolution on Shared Foundations

### 6.1 Search Is an Entry Point, Not the Final Destination

The objective is not to make every business system look like a search system.

Search is an engineering entry point because it provides a demanding environment for developing and validating a reusable approach.

Once the common foundations have been established, other business domains can adopt the same methodology independently.

Storage, CDN, offline processing, and content systems have different business objectives and domain semantics.

They should retain those differences.

What they can share is the underlying infrastructure for describing data, defining operations, composing computation, and executing logical expressions.

This distinction is fundamental:

**What should be reused is the common Data & Compute foundation, not the business architecture of the search system.**

### 6.2 Storage Systems

A storage system is concerned with reliably accepting, preserving, managing, and providing data.

Its domain operations may include:

- Read.
- Write.
- Query.
- Update.
- Delete.
- Data transformation.
- Lifecycle management.
- Storage policy enforcement.
- Consistency-related operations.

These operations can be described through storage-specific interfaces and function definitions.

Their logical composition can be represented through a storage-oriented expression model where appropriate.

The underlying type system, data representations, function contracts, serialization, and runtime capabilities can reuse the shared foundation.

Storage retains its own semantics.

It does not need to redefine every common data and execution mechanism.

### 6.3 CDN Systems

A CDN is concerned with delivering content efficiently and reliably.

Its domain capabilities include:

- Content identification.
- Cache management.
- Routing.
- Origin retrieval.
- Content delivery.
- Cache invalidation.
- Access control.
- Delivery policy evaluation.

These operations can be expressed through CDN-specific definitions and computational expressions.

A CDN-oriented expression model can describe delivery logic and policy composition.

The shared infrastructure can provide type definitions, data contracts, function metadata, and reusable execution capabilities.

The result is not a search system implemented as a CDN.

It is a CDN built using the same underlying methodology.

### 6.4 Offline Processing

Offline systems are concerned with large-scale batch computation and data transformation.

They commonly involve:

- Data ingestion.
- Filtering.
- Transformation.
- Aggregation.
- Grouping.
- Sorting.
- Multi-stage computation.
- Output generation.

These workloads share many computational characteristics with search systems.

They benefit from explicit data models, composable operations, and an execution model that can choose appropriate implementations.

SQL IR is particularly relevant to this domain because relational and batch-oriented computation already have established declarative expression models.

The shared Data & Compute foundation makes it possible to reuse type semantics, data access, function definitions, and Array-oriented execution.

### 6.5 Content Systems

Content systems process and manage information throughout its lifecycle.

Their operations may include:

- Content ingestion.
- Parsing.
- Classification.
- Transformation.
- Validation.
- Review.
- Publication.
- Distribution.

Different content types have different semantic requirements.

Documents, images, audio, and other content should not be treated as interchangeable binary objects.

They require explicit type semantics and corresponding processing functions.

A content-oriented model can define these capabilities while sharing the common data and function infrastructure.

### 6.6 Parallel Development Across Domains

The resulting architecture can be represented as:

```text
                  Shared Data & Compute Foundation
                                  |
          +-----------------------+-----------------------+
          |                       |                       |
          v                       v                       v
     Search Domain           Storage Domain           CDN Domain
          |                       |                       |
     Search IDL              Storage IDL               CDN IDL
          |                       |                       |
     Search IR               Storage IR                 CDN IR
          |                       |                       |
     Search Engine           Storage Engine             CDN Engine
          |                       |                       |
          v                       v                       v
      Search Results          Stored Data              Delivered Content

          +-----------------------+-----------------------+
                                  |
                  +---------------+---------------+
                  |                               |
                  v                               v
             Offline Domain                 Content Domain
                  |                               |
              Offline IR                     Content IR
                  |                               |
             Compute Engine                  Content Engine
                  |                               |
                  v                               v
             Processed Data                 Published Content
```

The domains evolve independently.

Each domain defines its own objectives, data semantics, operations, and logical expressions.

They share the common infrastructure needed to describe and execute computation.

This provides a way to expand the system horizontally across business domains without rebuilding the entire technical foundation for each one.

### 6.7 The Architectural Advantage

Without shared foundations, each business system tends to establish its own:

- Type definitions.
- Data representations.
- Function interfaces.
- Serialization mechanisms.
- Runtime conventions.
- Execution abstractions.

Some differences are genuinely domain-specific.

Others are repeated infrastructure work.

The objective is to separate these two categories.

Domain-specific semantics remain local to their respective systems.

Common data and computation capabilities become reusable infrastructure.

This allows multiple systems to evolve in parallel while reducing duplicated foundational engineering.

---

## 7. From IDL to SQL IR: A New Method of Building Business Systems

The transition from search to other business domains requires a systematic way to describe their data and computation.

Two mechanisms are particularly important: IDL and domain-specific IR.

They solve different problems and should be treated as complementary.

### 7.1 IDL: Making Data and Capabilities Explicit

IDL provides a formal description of data structures, types, and interfaces.

Its value is not limited to generating source code.

A well-defined IDL can establish machine-understandable contracts that are consumed by multiple parts of a system.

These contracts can support:

- Type checking.
- Schema compilation.
- Metadata construction.
- Language-specific code generation.
- Data access.
- Serialization.
- Function definition.
- Cross-system integration.

The critical change is that data and interface definitions become explicit semantic artifacts rather than conventions hidden inside application code.

Once these artifacts exist, multiple systems can interpret and reuse them.

### 7.2 SQL IR: Making Business Logic Computationally Explicit

IDL describes data and capabilities.

It does not, by itself, describe how a complex computation should be composed.

This is the role of a logical expression model.

SQL IR is one example of such a model.

It represents relational and computational logic in a form that can be analyzed, transformed, optimized, and executed.

Other domains may require their own expression models.

A storage system, CDN, search system, and content system do not necessarily share the same business operators or logical algebra.

Forcing them into one universal IR would confuse shared infrastructure with domain semantics.

The goal is not to make every business system use SQL.

The goal is to make different domain expressions share a common foundation.

### 7.3 The Relationship Between IDL and Domain IR

The relationship can be summarized as follows:

| Layer | Responsibility |
|---|---|
| IDL | Define data structures, types, and interfaces |
| TypeInfo | Provide shared type semantics |
| Data Model | Define common data representations |
| Function Model | Define logical operations and their implementations |
| Domain IR | Express domain-specific computational logic |
| Compiler | Resolve and validate definitions and expressions |
| Compute Engine | Determine how logical computations are executed |
| Runtime | Manage data access, function dispatch, and execution resources |
| Verification | Evaluate whether the resulting behavior meets the objective |

IDL and IR are complementary.

IDL establishes what data and capabilities mean.

Domain IR establishes how those capabilities are composed into computations.

The execution infrastructure connects those logical descriptions to concrete implementations.

### 7.4 Domain Systems Become More Declarative

With these foundations, a business system can be constructed around explicit definitions rather than relying entirely on hand-written implementation.

A typical development process becomes:

1. Define domain data and types.
2. Define domain functions and operations.
3. Define the logical expression model.
4. Construct expressions for business objectives.
5. Validate types, constraints, and semantics.
6. Compile or transform expressions.
7. Select execution implementations.
8. Execute through the Runtime.
9. Evaluate the resulting output.

This does not eliminate programming.

It changes where programming effort is concentrated.

Developers focus more on defining business semantics, composing capabilities, and validating outcomes, while shared infrastructure handles reusable data and computation mechanisms.

---

## 8. From Domain Expressions to a Unified Data & Compute Model

### 8.1 Why Domain IRs Need a Common Foundation

If multiple domains adopt expression-oriented development, a new problem becomes visible.

Each domain needs to describe data, operations, and execution.

If every domain independently builds its own type system, data representation, function metadata, and runtime conventions, the same foundational problems will be solved repeatedly.

This would reproduce the fragmentation that the architecture is intended to reduce.

The solution is to identify which semantics are genuinely shared across domains and establish them as a common model.

The common model should not absorb every domain-specific concept.

It should define the foundations required by different expression systems to work with data and computation consistently.

This is the architectural transition from domain-specific IRs to a unified Data & Compute Model.

### 8.2 TypeInfo: Shared Type Semantics

Different domains need to describe data types.

They need to know:

- What a value represents.
- What its logical type is.
- How structured types relate to one another.
- What constraints apply.
- How types are interpreted by different systems.

A compiler's internal type representation is not sufficient for this purpose.

A common type contract must be usable across schema compilation, runtime data access, function definitions, serialization, and system integration.

This motivates TypeInfo.

TypeInfo provides shared logical type semantics independently of a particular compiler's AST, generated language objects, or runtime memory layout.

Logical type semantics must remain distinct from physical representation.

The same logical type may have different physical representations in different execution environments.

### 8.3 Data Model: Shared Data Representations

Different domains also need consistent ways to represent and access data.

Shark establishes three fundamental data representations:

- Value.
- Row.
- Array.

Value represents a single logical value.

Row represents a structured record whose fields may have different types.

Array represents a collection of elements governed by a common element type.

These representations share TypeInfo but do not need to share the same physical layout.

This distinction is essential.

A logical data representation should not be confused with a particular memory layout or encoding strategy.

Array is especially important because batch-oriented computation is fundamental to data processing, search, and AI workloads.

An Array should not be reduced to a collection of independently allocated Value objects.

It is a fundamental data representation that allows the Runtime to operate on collections efficiently.

Tensor is represented through the type system as a type with its own semantics and structure. It does not require introducing a fourth fundamental data representation.

### 8.4 Function Model: Shared Operation Semantics

Data alone is not sufficient.

Different systems need to define operations over data.

However, a logical function definition should not be tied to one concrete implementation.

This motivates the separation between Function TypeInfo and Function Instance.

Function TypeInfo describes the logical function:

- Function identity.
- Parameters.
- Return type.
- Constraints.
- Semantic contract.

Function Instance represents a concrete implementation.

A single logical function can have multiple implementations, such as:

- Scalar implementation.
- Vectorized implementation.
- SIMD implementation.
- Hardware-specific implementation.
- Distributed or remote implementation.

The same logical operation can therefore be executed differently without changing its semantic definition.

Servlet groups related functions and operators into functional units.

It provides an organizational mechanism for discovering and managing related operations.

This function model is important because different domain IRs can reference shared logical operations without depending directly on local implementation details.

### 8.5 Compiler: From Definitions and Expressions to Semantic Artifacts

The Compiler provides the mechanism for turning definitions and expressions into validated semantic representations.

It handles:

- Parsing.
- Symbol resolution.
- Type binding.
- Constraint evaluation.
- Semantic validation.
- Schema compilation.
- Typed expression construction.
- IR transformations.
- Backend generation.

The Compiler should establish the relationship between source definitions, shared metadata, and executable expressions.

Compiler-internal structures remain implementation details.

The resulting semantic artifacts should be usable by other components independently of the original source representation.

### 8.6 Runtime: Connecting Logical Computation to Concrete Execution

The Runtime connects logical definitions and expressions with actual implementations.

It interprets TypeInfo, accesses data, discovers Function Instances, selects suitable implementations, and executes computations.

This separation is what makes multiple execution strategies possible.

The logical expression does not need to contain process-local function pointers, hardware contexts, or other implementation resources.

The Runtime determines which available implementation can satisfy the expression's requirements.

This allows different nodes and environments to provide different implementations while retaining common logical semantics.

### 8.7 Serialization: Making the Model Portable

A common model must also support data exchange.

Serialization should be driven by type semantics and data access contracts.

Logical types, runtime memory layouts, physical encodings, and external serialization formats must remain distinct.

The Serializer owns format-specific encoding and decoding.

TypeInfo provides the semantic information required to interpret data.

Data representations provide access to their contents.

Generated objects can provide efficient data access mechanisms without becoming the primary owners of serialization algorithms.

This makes data exchange less dependent on one generated language representation or one Runtime implementation.

### 8.8 The Unified Foundation

Together, these components establish a common foundation:

```text
                 Shared Data & Compute Model
                             |
          +------------------+------------------+
          |                  |                  |
          v                  v                  v
       TypeInfo           Data Model        Function Model
          |                  |                  |
          +------------------+------------------+
                             |
          +------------------+------------------+
          |                  |                  |
          v                  v                  v
       Compiler          Serialization        Runtime
          |                                     |
          v                                     v
      Domain IR                           Function Instances
          |                                     |
          +------------------+------------------+
                             |
                             v
                       Computation
                             |
                             v
                           Result
```

The purpose of this model is not to unify every domain's logical expression.

It is to provide a common semantic and execution foundation beneath different domain-specific expression systems.

---

## 9. Shark: A Unified Data & Compute Infrastructure

### 9.1 Why Shark Exists

Shark emerges from the need to extract common capabilities from the engineering practice of complex computational systems.

Kumo Search provides the practical context in which expression-oriented computation is developed and exercised.

The next step is to make the underlying type, data, function, and execution foundations reusable across domains.

This is the purpose of Shark.

Shark is not simply an IDL compiler, a serialization library, a SQL engine, or a replacement for an existing AI framework.

It is intended to provide a shared foundation for describing data, defining operations, composing computation, and executing logical expressions.

Its architectural responsibilities include:

- Shared type semantics through TypeInfo.
- Fundamental data representations through Value, Row, and Array.
- Logical function definitions through Function TypeInfo.
- Concrete implementations through Function Instances.
- Function organization through Servlets.
- Typed computational expressions through IR.
- Execution through Runtime.
- Portable data exchange through Serialization.

These capabilities are designed to support multiple application domains without forcing them to adopt identical business semantics.

### 9.2 One Foundation, Multiple Domain Models

The most important architectural decision is to distinguish the common foundation from domain-specific logic.

Search retains search semantics.

Storage retains storage semantics.

CDN retains delivery semantics.

Offline processing retains its data transformation and analytical semantics.

Content systems retain their content lifecycle and processing semantics.

AI computing retains its model and graph computation semantics.

These domains may use different IDLs, expression models, optimization rules, and execution strategies.

They can nevertheless share the same underlying type, data, function, serialization, and runtime foundations.

This avoids two opposite mistakes:

1. Building a completely independent technical foundation for every domain.
2. Forcing every domain into one universal business expression model.

The first creates unnecessary duplication.

The second destroys useful domain-specific semantics.

Shark aims to establish the common layer between them.

### 9.3 Beyond Search

The search system is an important engineering origin, but Shark is not limited to search.

Its intended scope includes:

- Traditional programming.
- Large-scale data processing.
- AI computing.
- Multimodal computing.
- Distributed computation.
- AI Agent-oriented computation.

The same logical type and function contracts can be reused across these environments.

Different Runtime implementations can provide different execution capabilities.

Different domain expressions can compose the common functions and data representations in domain-appropriate ways.

This is how a foundation developed under the demands of a complex search system can evolve into infrastructure for broader software development.

### 9.4 What Shark Does Not Attempt to Replace

A shared foundation does not eliminate the need for specialized systems.

Shark does not attempt to replace:

- Programming languages.
- SQL and relational query semantics.
- Database query optimizers.
- AI model frameworks.
- Automatic differentiation systems.
- GPU execution frameworks.
- Storage engines.
- Communication libraries.
- Distributed schedulers.
- Agent planning systems.

These systems solve domain-specific problems that should remain in their appropriate layers.

Shark provides reusable data and computation capabilities beneath them.

Its value comes from reducing duplicated foundational work while preserving the ability of higher-level systems to evolve independently.

---

## 10. Redefining Software Development

### 10.1 The Development Object Changes

The previous chapters describe a progression:

- Software development begins with delivering results.
- Results must be expressed through explicit objectives and constraints.
- Expressions make logical computation independent of implementation.
- SQL IR provides a practical expression model for complex search computation.
- Search practice exposes the need for reusable data and computation foundations.
- Different business domains can build their own expressions on top of those foundations.
- Shark provides the common model and Runtime required to support this approach.

The resulting change is deeper than a new programming framework.

It changes the object that developers primarily work with.

In a traditional implementation-centered workflow, developers spend much of their time organizing:

- Source files.
- Classes.
- Functions.
- Modules.
- APIs.
- Control flow.
- Infrastructure integrations.

In an outcome-oriented workflow, the primary focus shifts toward:

- Objectives.
- Constraints.
- Data semantics.
- Available capabilities.
- Logical expressions.
- Execution requirements.
- Result evaluation.

The implementation remains necessary, but it becomes one of the mechanisms through which the system realizes the desired result.

### 10.2 From Writing Code to Organizing Computation

This does not mean that developers stop writing code.

Specialized algorithms, runtime implementations, execution backends, and infrastructure components will continue to require substantial engineering work.

The change is that application development no longer needs to express every business objective directly through low-level implementation.

Developers can increasingly define the data and operations involved, compose them into logical expressions, and allow the underlying infrastructure to handle reusable execution mechanisms.

This creates a higher level of abstraction without removing the ability to control concrete execution.

The goal is not to hide all complexity.

The goal is to make complexity explicit at the appropriate layer.

### 10.3 AI Changes How Expressions Are Produced

AI makes this direction particularly significant.

The traditional AI programming model is primarily based on translating natural language into source code.

The user describes a requirement, and AI generates code using existing programming languages, libraries, and APIs.

However, this still requires AI to navigate a large amount of implementation detail.

An expression-oriented system offers another possibility.

AI can participate in:

1. Understanding the objective.
2. Identifying relevant data.
3. Discovering available functions and capabilities.
4. Understanding type and function constraints.
5. Constructing typed expressions.
6. Exploring alternative compositions.
7. Invoking execution.
8. Evaluating the results.
9. Refining the expressions.

The important difference is that AI operates on an explicit computational model rather than relying exclusively on source-code generation.

A typed expression can be validated before execution.

Function metadata can describe available operations.

TypeInfo can provide semantic information about data.

The Runtime can execute the expression through registered implementations.

This gives AI a more structured environment in which to participate in software development.

### 10.4 From Code Generation to Result-Oriented Exploration

Kumo Search demonstrates why expression-based exploration is valuable.

Different search expressions and execution strategies can produce different outcomes.

The system can evaluate those outcomes and use the feedback to refine the computation.

This principle can extend beyond search.

A business objective may admit multiple valid computational solutions.

Some may be faster. Others may consume fewer resources or produce better quality under particular constraints.

An expression-oriented system creates the possibility of exploring these alternatives within a defined semantic space.

AI can help construct and evaluate alternatives.

The Compiler validates expressions.

The Runtime executes them.

The verification system evaluates the results.

The final authority remains the objective and its acceptance criteria, not the generated expression or the AI system itself.

### 10.5 Verification Becomes Part of Development

Outcome-oriented development requires verification to become a first-class concern.

Traditional testing often focuses on implementation behavior:

- Does the function return the expected value?
- Does the interface respond correctly?
- Does the module pass its tests?
- Does the service start successfully?

These checks remain necessary.

However, they do not always establish whether the system delivers the intended business result.

Search makes this distinction obvious.

A search system can pass functional tests while producing poor relevance.

An offline pipeline can finish successfully while generating incorrect business aggregates.

A CDN can serve content while failing its delivery objectives.

Therefore, verification must cover multiple levels:

| Verification Level | Question |
|---|---|
| Semantic | Is the expression valid? |
| Type | Are data and function types compatible? |
| Execution | Does the computation execute correctly? |
| Performance | Does execution satisfy resource and latency constraints? |
| Quality | Does the output meet the required quality criteria? |
| Business | Does the result satisfy the original objective? |

These levels should form a continuous feedback mechanism.

A system that can describe a computation but cannot evaluate its result is only partially outcome-oriented.

### 10.6 A New Software Production Model

The emerging model can be summarized as:

```text
                 Human / Business Objective
                            |
                            v
                    Outcome Definition
                            |
                            v
                   Constraints & Semantics
                            |
                            v
                  Data and Function Discovery
                            |
                            v
                   Typed Logical Expression
                            |
                            v
                  Compilation and Validation
                            |
                            v
                  Optimization and Selection
                            |
                            v
                      Runtime Execution
                            |
                            v
                       Result Evaluation
                            |
                            v
                     Feedback and Refinement
                            |
                            +------> Repeat
```

In this model:

- Humans establish objectives and constraints.
- AI can assist in interpreting objectives and constructing expressions.
- Shared models provide consistent data and function semantics.
- Compilers validate and transform expressions.
- Execution engines determine suitable computation strategies.
- Runtime executes concrete implementations.
- Verification evaluates the delivered results.

This is not a claim that every stage can already be automated.

It is a direction for reorganizing software production around explicit objectives and executable semantics.

---

## 11. The Long-Term Direction

The transition from implementation-centered development to outcome-oriented development will not happen through one compiler, one Runtime, or one AI model.

It requires a foundation that makes data, computation, and execution explicit and reusable.

The progression explored here is:

1. Recognize that the fundamental purpose of software development is delivering results.
2. Make objectives and constraints explicit.
3. Represent computation through logical expressions.
4. Separate expressions from concrete implementations.
5. Use Kumo Search to exercise this model under demanding online search requirements.
6. Extract reusable data and computation foundations from domain-specific engineering practice.
7. Allow storage, CDN, offline processing, content, and other domains to develop their own IDLs and expression models on the shared foundation.
8. Establish Shark as the common Data & Compute infrastructure.
9. Enable more systematic, verifiable, and increasingly AI-assisted software production.

The ultimate direction is not simply to make existing software development faster.

It is to reduce the amount of repetitive implementation work required to deliver new software capabilities.

It is to make business objectives easier to express, computational capabilities easier to compose, execution strategies easier to optimize, and results easier to verify.

The most important shift is from asking:

**How should we implement this software?**

Toward asking:

**What result must be delivered, how can it be expressed precisely, and what is the best way to execute and verify it?**

That is the direction in which software development should evolve.

---

## Conclusion

Software development is fundamentally the process of delivering results through computation.

Code, frameworks, architectures, and infrastructure are mechanisms for achieving that purpose. They should not become the purpose themselves.

Kumo Search provides an important engineering context for exploring this idea. By organizing complex search computation through SQL IR and exercising the architecture under the performance, complexity, and result-evaluation requirements of large-scale online search, it provides a practical path toward more general computational abstractions.

The experience also reveals that search is not the only domain that needs these capabilities.

Storage, CDN, offline processing, content systems, and other business domains all need to describe data, define operations, compose logic, execute computations, and verify results.

They should be able to develop their own domain-specific IDLs, expressions, and execution strategies while sharing a common Data & Compute foundation.

Shark is the infrastructure emerging from this direction.

Its purpose is to provide shared type semantics, data representations, function definitions, compilation, execution, and serialization capabilities that allow different computational domains to evolve independently without repeatedly rebuilding the same foundations.

The long-term objective is a different model of software production:

**People define the objectives. Systems express the computation. Runtime executes the capabilities. Verification determines whether the results are correct.**

Software development moves from organizing implementations toward organizing the delivery of results.

**From code production to outcome delivery. From isolated systems to shared computational foundations. From implementation-centered development to result-oriented software production.**

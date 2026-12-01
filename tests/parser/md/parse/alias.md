# Parse aliases

## Typedef and using

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Foo {
    required int32 x @ 1;
}

typedef Foo Bar;
using Baz = Foo;
```

```expect
edition sk2026
package demo
struct Foo
field Foo.x @1 : int32
alias Bar -> Foo
alias Baz -> Foo
```

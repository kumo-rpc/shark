# Bind aliases

## Typedef resolves to struct

- type: shark-bind

```input
edition = "sk2026";
package "demo";

struct Foo {
    required int32 x @ 1;
}

typedef Foo Bar;
```

```expect
edition sk2026
package demo
struct Foo
field Foo.x @1 : int32
alias Bar -> demo.Foo
```

# Bind type resolution

## Resolve builtin field type

- type: shark-bind

```input
edition = "sk2026";
package "demo";

struct Foo {
    required int32 x @ 1;
    optional string name @ 2;
}
```

```expect
edition sk2026
package demo
struct Foo
field Foo.x @1 : int32
field Foo.name @2 : string
```

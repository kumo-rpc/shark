# Parse structs

## Minimal struct

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Foo {
    required int32 x @ 1;
}
```

```expect
edition sk2026
package demo
struct Foo
field Foo.x @1 : int32
```

## Nested struct and union

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Outer {
    optional string name @ 1;
    struct Inner {
        required int64 id @ 1;
    };
    union Choice {
        optional int32 i @ 1;
        optional string s @ 2;
    };
}
```

```expect
edition sk2026
package demo
struct Outer
field Outer.name @1 : string
struct Outer.Inner
field Outer.Inner.id @1 : int64
union Outer.Choice
field Outer.Choice.i @1 : int32
field Outer.Choice.s @2 : string
```

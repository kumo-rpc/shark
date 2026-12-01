# Bind semantic errors

## Unknown field type

- type: shark-bind

```input
edition = "sk2026";
package "demo";

struct Foo {
    required Missing x @ 1;
}
```

```expect
case.shark:5:5 [SEMANTIC] error: type `Missing` was not bound
```

## Duplicate field number

- type: shark-bind

```input
edition = "sk2026";
package "demo";

struct Foo {
    required int32 a @ 1;
    optional int32 b @ 1;
}
```

```expect
case.shark:4:1 [SEMANTIC] error: field `b` number `1` duplicates field `a`
```

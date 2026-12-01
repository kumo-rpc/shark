# Parse fields

## Labels and defaults

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Foo {
    required int32 id @ 1;
    optional string name @ 2 = "x";
    optional bool ok @ 3 = true;
    optional int64 n @ 4 = -7;
}
```

```expect
edition sk2026
package demo
struct Foo
field Foo.id @1 : int32
field Foo.name @2 : string = "x"
field Foo.ok @3 : bool = true
field Foo.n @4 : int64 = -7
```

## Container field types

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Foo {
    optional list<int32> nums @ 1;
    optional map<string, int64> index @ 2;
    optional set<string> tags @ 3;
}
```

```expect
edition sk2026
package demo
struct Foo
field Foo.nums @1 : list<int32>
field Foo.index @2 : map<string, int64>
field Foo.tags @3 : set<string>
```

# Bind nested references

## Nested type and using alias

- type: shark-bind

```input
edition = "sk2026";
package "demo";

struct Outer {
    struct Inner {
        required int64 id @ 1;
    };
    optional Outer.Inner child @ 1;
}

using InnerRef = Outer.Inner;

struct Holder {
    optional Outer.Inner nested @ 1;
    optional InnerRef via_alias @ 2;
}
```

```expect
edition sk2026
package demo
struct Outer
field Outer.child @1 : Outer.Inner
struct Outer.Inner
field Outer.Inner.id @1 : int64
struct Holder
field Holder.nested @1 : Outer.Inner
field Holder.via_alias @2 : Outer.Inner
alias InnerRef -> demo.Outer.Inner
```

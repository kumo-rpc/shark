# Parse generics

## Generic struct with constraint

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Slot<T[is_integer]> {
    optional T n @ 1;
}

struct Pair<K[is_integer or is_string], V[not is_void]> {
    optional list<K> keys @ 1;
    optional V value @ 2;
}
```

```expect
edition sk2026
package demo
struct Slot<T[is_integer]>
field Slot<T[is_integer]>.n @1 : T
struct Pair<K[is_integer or is_string], V[not is_void]>
field Pair<K[is_integer or is_string], V[not is_void]>.keys @1 : list<K>
field Pair<K[is_integer or is_string], V[not is_void]>.value @2 : V
```

## Instantiated generic field type

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Slot<T> {
    optional T n @ 1;
}

struct Holder {
    optional Slot<int32> slot @ 1;
}
```

```expect
edition sk2026
package demo
struct Slot<T>
field Slot<T>.n @1 : T
struct Holder
field Holder.slot @1 : Slot<int32>
```

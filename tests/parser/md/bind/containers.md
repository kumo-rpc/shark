# Bind container types

## List map and set fields

- type: shark-bind

```input
edition = "sk2026";
package "demo";

struct Point {
    required int32 x @ 1;
    required int32 y @ 2;
}

struct Holder {
    optional list<int32> nums @ 1;
    optional map<string, Point> index @ 2;
    optional set<string> tags @ 3;
    optional list<Point> points @ 4;
}
```

```expect
edition sk2026
package demo
struct Point
field Point.x @1 : int32
field Point.y @2 : int32
struct Holder
field Holder.nums @1 : list<int32>
field Holder.index @2 : map<string, Point>
field Holder.tags @3 : set<string>
field Holder.points @4 : list<Point>
```

## Generic instantiation

- type: shark-bind

```input
edition = "sk2026";
package "demo";

struct Slot<T[is_integer]> {
    optional T n @ 1;
}

struct Holder {
    optional Slot<int32> slot @ 1;
}
```

```expect
edition sk2026
package demo
struct Slot<T[is_integer]>
field Slot<T[is_integer]>.n @1 : T
struct Holder
field Holder.slot @1 : Slot<int32>
```

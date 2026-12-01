# Parse annotations

## File and member annotations

- type: shark-parse

```input
edition = "sk2026";
package "demo";

annotation@ scope = "file";
annotation.cpp header = "demo.h";

annotation key = "point";
struct Point {
    annotation key = "x";
    required int32 x @ 1;
}
```

```expect
edition sk2026
package demo
annotation@ scope
annotation.cpp header
annotation key
struct Point
annotation key
field Point.x @1 : int32
```

# Parse enums

## Plain enum

- type: shark-parse

```input
edition = "sk2026";
package "demo";

enum Color {
    RED = 0;
    GREEN = 1;
}
```

```expect
edition sk2026
package demo
enum Color
enum_value Color.RED
enum_value Color.GREEN
```

## Nested enum class

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Box {
    enum class Kind : uint16 {
        A = 1;
        B = 2;
    };
}
```

```expect
edition sk2026
package demo
struct Box
enum Box.Kind
enum_value Box.Kind.A
enum_value Box.Kind.B
```

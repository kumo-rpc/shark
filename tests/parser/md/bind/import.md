# Bind imports

## Import resolves foreign type

- type: shark-bind

```input
edition = "sk2026";
package "demo";

import "tests/parser/fixtures/dep.shark";

struct Holder {
    optional Point p @ 1;
}
```

```expect
edition sk2026
package demo
import tests/parser/fixtures/dep.shark
struct Holder
field Holder.p @1 : Point
```

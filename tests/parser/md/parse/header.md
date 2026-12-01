# Parse header

## Edition package and imports

- type: shark-parse

```input
edition = "sk2026";
package "demo";
package.cpp "demo.cpp";
import "other.shark";
import.cpp "cpp/other.h";
```

```expect
edition sk2026
package demo
package.cpp demo.cpp
import other.shark
import.cpp cpp/other.h
```

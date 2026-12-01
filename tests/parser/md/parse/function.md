# Parse functions

## Free functions

- type: shark-parse

```input
edition = "sk2026";
package "demo";

function void ping();

function int64 add(
    required int64 a @ 1,
    optional int64 b @ 2 = 0,
);
```

```expect
edition sk2026
package demo
function void ping
function int64 add
param add.a @1 : int64
param add.b @2 : int64
```

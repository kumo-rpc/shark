# Bind servlets

## Servlet method types resolve

- type: shark-bind

```input
edition = "sk2026";
package "demo";

servlet Read {
    function int64 get(required string key @ 1);
    function void ping();
}
```

```expect
edition sk2026
package demo
servlet Read
function int64 Read.get
param Read.get.key @1 : string
function void Read.ping
```

# Parse servlets

## Servlet with methods and base

- type: shark-parse

```input
edition = "sk2026";
package "demo";

servlet Read {
    function int64 get(required string key @ 1);
}

annotation key = "query";
servlet Query : Read {
    function void ping();
}
```

```expect
edition sk2026
package demo
servlet Read
function int64 Read.get
param Read.get.key @1 : string
annotation key
servlet Query : Read
function void Query.ping
```

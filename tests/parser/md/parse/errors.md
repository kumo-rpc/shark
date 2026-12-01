# Parse syntax errors

## Missing field number

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Foo {
    required int32 x;
}
```

```expect
case.shark:5:5 [SYNTAX] error: expected `@`, but got `;`
```

## Bad field label

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Foo {
    int32 x @ 1;
}
```

```expect
case.shark:4:1 [SYNTAX] error: expected a field, but got `int32`
```

## Constexpr field without value

- type: shark-parse

```input
edition = "sk2026";
package "demo";

struct Foo {
    constexpr int32 k @ 1;
}
```

```expect
case.shark:5:5 [SYNTAX] error: constexpr field `k` requires a value
```

## Missing package quote close

- type: shark-parse

```input
edition = "sk2026";
package "demo;

struct Foo {
    required int32 x @ 1;
}
```

```expect
case.shark:2:1 [SYNTAX] error: Double quoted string is not closed
```

## Bad import path

- type: shark-parse

```input
edition = "sk2026";
package "demo";
import other.shark;
```

```expect
case.shark:3:1 [SYNTAX] error: expected an import path in the form `import "path"` or `import 'path'`, but got `other`
```

## Servlet missing name

- type: shark-parse

```input
edition = "sk2026";
package "demo";

servlet {
    function void ping();
}
```

```expect
case.shark:4:1 [SYNTAX] error: expected a type name, but got `{`
```

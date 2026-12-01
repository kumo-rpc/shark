# Json map

Maps are represented as flat arrays of alternating key/value entries.

## String to int64

- type: shark-json
- message: Tagged

```input
{"scores":["a",1,"b",2]}
```

```expect
{"scores":["a",1,"b",2]}
```

## String to string

- type: shark-json
- message: Tagged

```input
{"labels":["env","prod","zone","a"]}
```

```expect
{"labels":["env","prod","zone","a"]}
```

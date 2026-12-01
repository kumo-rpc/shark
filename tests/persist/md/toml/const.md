# Toml const values

Enum fields roundtrip numerically (ConstKind: LIST=6, MAP=7, STRUCT=8, STRING=4, INT64=2).

## List of const values

- type: shark-toml
- message: ConstValue

```input
kind = 6
[[elements]]
kind = 2
int_value = 1
[[elements]]
kind = 4
string_value = "two"
```

```expect
kind = 6

[[elements]]
int_value = 1
kind = 2

[[elements]]
kind = 4
string_value = 'two'
```

## Map entries

- type: shark-toml
- message: ConstValue

```input
kind = 7
[[entries]]
[entries.key]
kind = 4
string_value = "limit"
[entries.value]
kind = 2
int_value = 64
```

```expect
kind = 7

[[entries]]

    [entries.key]
    kind = 4
    string_value = 'limit'

    [entries.value]
    int_value = 64
    kind = 2
```

## Struct fields

- type: shark-toml
- message: ConstValue

```input
kind = 8
[[fields]]
field = "level"
[fields.value]
kind = 2
int_value = 1
```

```expect
kind = 8

[[fields]]
field = 'level'

    [fields.value]
    int_value = 1
    kind = 2
```

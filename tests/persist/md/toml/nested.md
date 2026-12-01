# Toml nested

## ConstIdent

- type: shark-toml
- message: ConstIdent

```input
name = "kRed"
enum_type = "Color"
enumerator = "RED"
```

```expect
enum_type = 'Color'
enumerator = 'RED'
name = 'kRed'
```

## TypeName with arguments

- type: shark-toml
- message: TypeName

```input
name = "list"
[[arguments]]
name = "int32"
```

```expect
name = 'list'

[[arguments]]
name = 'int32'
```

## Field with type_ref

- type: shark-toml
- message: Field

```input
name = "x"
id = 1
[type_ref]
name = "int32"
```

```expect
id = 1
name = 'x'

[type_ref]
name = 'int32'
```

## Import

- type: shark-toml
- message: Import

```input
path = "other.shark"
classify = "cpp"
```

```expect
classify = 'cpp'
path = 'other.shark'
```

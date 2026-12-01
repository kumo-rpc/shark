# Toml Enum

## Array of tables

- type: shark-toml
- message: Enum

```input
name = "Color"
[[values]]
name = "RED"
value = 1
[[values]]
name = "BLUE"
value = 2
```

```expect
name = 'Color'

[[values]]
name = 'RED'
value = 1

[[values]]
name = 'BLUE'
value = 2
```

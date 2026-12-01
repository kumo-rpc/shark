# Toml map

## String to int64

- type: shark-toml
- message: Tagged

```input
[scores]
a = 1
b = 2
```

```expect
[scores]
a = 1
b = 2
```

## String to string

- type: shark-toml
- message: Tagged

```input
[labels]
env = "prod"
zone = "a"
```

```expect
[labels]
env = 'prod'
zone = 'a'
```

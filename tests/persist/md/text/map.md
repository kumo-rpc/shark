# Text map

## String to int64

- type: shark-text
- message: Tagged

```input
scores [ "a" 1 "b" 2 ]
```

```expect
scores {
  key: "a"
  value: 1
}
scores {
  key: "b"
  value: 2
}
```

## String to string

- type: shark-text
- message: Tagged

```input
labels [ "env" "prod" "zone" "a" ]
```

```expect
labels {
  key: "env"
  value: "prod"
}
labels {
  key: "zone"
  value: "a"
}
```

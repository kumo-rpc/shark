# Toml errors

## Unknown key

- type: shark-toml
- message: Package

```input
package = "x"
nope = 1
```

```expect
error: toml unknown key: nope
```

## Parse error

- type: shark-toml
- message: Package

```input
package = 
```

```expect
error: Error while parsing key-value pair: encountered end-of-file
```

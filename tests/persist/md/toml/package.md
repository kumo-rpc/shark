# Toml Package

## String list

- type: shark-toml
- message: Package

```input
package = "demo"
leading_comments = ["a", "bc"]
```

```expect
leading_comments = [ 'a', 'bc' ]
package = 'demo'
```

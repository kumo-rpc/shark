toml format (config)
====================

TOML is a **configuration document** projection of Shark messages. It is **not** a general Message dump (unlike JSON).
Unsupported shapes fail hard.

Library: [toml++](https://github.com/marzer/tomlplusplus) via vcpkg `tomlplusplus`. Shark only maps Message ↔
`toml::table` / values; it does not implement a TOML parser.

## Mapping

| Shark                            | TOML                                   |
|----------------------------------|----------------------------------------|
| root struct                      | document table                         |
| nested struct field              | sub-table (`[a.b]` / dotted keys)      |
| bool / int / float / string      | native TOML value                      |
| optional unset                   | key omitted                            |
| explicit NULL                    | **unsupported** (error)                |
| `list`/`set` of scalar or string | TOML array                             |
| `list`/`set` of struct           | **one** level of `[[array.of.tables]]` |
| `map` with **string** keys       | sub-table                              |
| enum                             | underlying integer                     |
| int128 / uint128                 | decimal **string**                     |

Root must be a plain struct (not list/set/map).

## Rejected in v1

- Nested containers: `list<list<…>>`, `list<map<…>>`, map values that are list/map, etc.
- Array-of-tables deeper than one level (struct elements must not contain another struct-list)
- Map keys that are not `string`
- Binary `bytes`
- Writing explicit null / empty presence as a TOML null

Extra keys on read → **error** (strict config). Missing keys → field unset.

## Example

```toml
package = "demo"

[[servers]]
host = "127.0.0.1"
port = 8080

[[servers]]
host = "10.0.0.1"
port = 9090
```

`leading_comments` style scalar lists:

```toml
package = "demo"
leading_comments = ["a", "bc"]
```

## API

- `TomlSerializer` → `toml()` string view after `Message::serialize`
- `TomlDeserializer` → `reset(text)` then `Message::deserialize`
- Containers use sequential `container_*` on `Deserializer` (not JSON indexed APIs)

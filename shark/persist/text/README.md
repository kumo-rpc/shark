text format
===========

Shark **text** is a **Message serialization** format at the same level as JSON:
`Message ↔` human-readable text. It is not an AST or document DOM, and it is not the TOML config projection.

Reference: protobuf **TextFormat** (see `refs/skkk/shark/persist/text/text_format.*`). Shark text follows that layout;
encoding is **schema-driven** (field type from
`TypeInfo` / field), same idea as the reference `cpp_type` switch.

| Format          | Role                               |
|-----------------|------------------------------------|
| JSON / **text** | General Message serialization      |
| toml            | Config projection (different tier) |
| wire            | On-wire binary                     |

## Syntax (TextFormat)

```text
package: "demo"
leading_comments: "a"
leading_comments: "bc"
values {
  name: "RED"
  value: 1
}
values {
  name: "BLUE"
  value: 2
}
```

- Fields by **schema name**: `name: value`
- Nested message: `name { ... }` (`:` before `{` optional)
- Repeated (`list` / `set`): same name on multiple lines, and/or short form `name: [ ... ]`
- Map entry: `name { key: ... value: ... }`
- Enums: name or integer
- Integers including int128/uint128: decimal tokens; parse/format via turbo `strings/numbers`
- `#` line comments: existing Shark lexer
- Unset fields omitted
- Unknown field names: keep on `unknown_fields` (JSON-style)

## Repeated read

Always **append**. `mark` the field; each scalar/`[]` element appends into the list/set. No clear-then-replace on each
occurrence.

## API

- `TextSerializer` → `text()` after `Message::serialize`
- `TextDeserializer` → `reset(text)` then `Message::deserialize`
- Containers use `container_*`; deserializer enables append mode for repeated fields

json format
===========

General **Message serialization** for interop: field names, nested objects and
arrays, unknown fields retained as text slices.

Same tier as [text](../text/README.md) (full Message dump). Distinct from
[toml](../toml/README.md) (strict config projection).

API: `JsonSerializer` / `JsonDeserializer` via `Serializer` / `Deserializer`
and `container_*`. Overview: [../README.md](../README.md).

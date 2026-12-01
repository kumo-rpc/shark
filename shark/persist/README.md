persist formats
===============

Shark persist maps **Message ↔ bytes/text** (and later columnar batches). Formats
share [`Serializer`](../persist.h) / [`Deserializer`](../persist.h) where they fit
row-oriented encode/decode. Columnar formats wait on vector support.

## Row-oriented

| Format | Summary | Detail |
|--------|---------|--------|
| **wire** | On-wire binary: fixed 32-bit LE tags, schema-driven payloads. Primary RPC/storage path. | [wire/README.md](wire/README.md) |
| **json** | General Message dump for interop. Field names, nested objects/arrays. | [json/README.md](json/README.md) |
| **text** | General Message dump aligned with protobuf TextFormat. Human-readable; same tier as JSON. | [text/README.md](text/README.md) |
| **toml** | **Config projection** (not a full Message dump). Strict shapes; nested containers rejected. | [toml/README.md](toml/README.md) |

## Columnar (after vector)

These belong with columnar / batch APIs (Arrow/Velox-style vectors), not the
current single-Message accessor path. Implement once vector support is ready.

| Format | Summary | Detail |
|--------|---------|--------|
| **flat** | Cap'n Proto–style zero-copy flat binary layout (builder/reader, not accessor wire). | [flat/README.md](flat/README.md) |
| **csv** | Tabular text; row/column projection over schema fields. | [csv/README.md](csv/README.md) |
| **parquet** | Columnar file format; batch read/write against Shark schema + vectors. | [parquet/README.md](parquet/README.md) |

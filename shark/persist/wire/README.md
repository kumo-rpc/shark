wire format
===================

Shark wire is **not** protobuf-wire compatible. Field headers use a fixed-width
tag; payloads follow only when needed.

## Tag

Every field begins with one **little-endian `uint32_t` tag** (exactly 4 bytes
on the wire). The logical layout (bit 0 = LSB) is:

```text
 31                               16 15        11  10   9   8  7                    0
+----------------------------------+-------------+----+---+---+----------------------+
|          field_number            |    type     | V  | S | I |    inline_value      |
|             (16 bits)            |  (5 bits)   |    |   |   |       (8 bits)       |
+----------------------------------+-------------+----+---+---+----------------------+
                                         ^         ^    ^   ^
                                         |         |    |   |
                                         |         |    |   +-- I: inline flag
                                         |         |    +------ S: set flag
                                         |         +----------- V: varint flag
                                         +--------------------- logical / physical kind
```

| Field           | Bits      | Width | Meaning |
|-----------------|-----------|-------|---------|
| `inline_value`  | `[7:0]`   | 8     | Inline payload when `I == 1` (bool / small integer). Ignored when `I == 0`. |
| `I` (inline)    | `[8]`     | 1     | `1` = value is carried in `inline_value` (no following payload for that scalar). `0` = a payload follows the tag. |
| `S` (set)       | `[9]`     | 1     | Presence relative to SQL-style NULL (see below). |
| `V` (varint)    | `[10]`    | 1     | Payload encoding mode when `I == 0` (see below). |
| `type`          | `[15:11]` | 5     | Logical / physical kind (0–31). Not a separate “wire type” enum: encoding width is chosen with `V` / `I`. |
| `field_number`  | `[31:16]` | 16    | Schema field id (`uint16_t`). |

`type` was narrowed from 6 bits to **5 bits** so the tag can carry an explicit **`V` (varint)** flag without growing past 32 bits.

Byte order on the wire (address increasing left → right):

```text
  +------+------+------+------+
  |  b0  |  b1  |  b2  |  b3  |   little-endian uint32
  +------+------+------+------+
     ^LSB                  MSB^
```

### Set flag (`S`) vs omission

Omission and `S` are different states (similar to SQL NULL vs “column not in row”):

| Situation                         | On the wire                         |
|-----------------------------------|-------------------------------------|
| Field never written               | No tag for that `field_number`      |
| Explicit empty / NULL             | Tag present, `S == 0`               |
| Field has a value                 | Tag present, `S == 1`               |

When `S == 0`, consumers must not treat `inline_value` or a following payload as a
real value (payload rules for NULL tags may omit the body; implementation TBD).

### Inline flag (`I`) and varint flag (`V`)

One decode path covers scalars: branch on `I`, then on `V`.

| `S` | `I` | `V` | Meaning |
|-----|-----|-----|---------|
| 0   | *   | *   | Explicit NULL (see above). |
| 1   | 1   | *   | Value is in `inline_value`. `V` is unused / should be `0`. |
| 1   | 0   | 1   | Payload after the tag is a **varint** (signed forms use zigzag where applicable). |
| 1   | 0   | 0   | Payload after the tag is **not** varint: fixed32/fixed64, or length-delimited (`uint32` length + bytes) for string / bytes / message / list / map, as implied by `type`. |

```text
  Inline scalar (e.g. bool):

  |<---- 4-byte tag ---->|
  +----------------------+
  | field|type|V|S=1|I=1 |  inline_value holds the value
  +----------------------+

  Varint payload (e.g. int32 / int64):

  |<---- 4-byte tag ---->|<-- varint -->|
  +----------------------+--------------+
  | field|type|V=1|S=1|I=0|   value     |
  +----------------------+--------------+

  Non-varint payload (fixed or length-delimited):

  |<---- 4-byte tag ---->|<-------- payload -------->|
  +----------------------+---------------------------+
  | field|type|V=0|S=1|I=0| fixed* or len + bytes    |
  +----------------------+---------------------------+
```

This keeps a **single** reader/writer shape: read tag → if `I` take inline → else if `V` read varint → else read fixed / length-delimited by `type`. There is no parallel “varint type vs fixed type” ladder in the type enum.

## WireType (5-bit placeholders)

Tag encode/decode helpers live in `shark/persist/wire/wire_tag.h` (`shark::wire::WireTag`).
`type` codes (0–31):

| Code | Name        | Notes |
|------|-------------|-------|
| 0    | `kVoid`     | placeholder |
| 1    | `kBool`     | often `I=1` |
| 2    | `kInt8`     | often `I=1` |
| 3    | `kUint8`    | often `I=1` |
| 4    | `kInt16`    | |
| 5    | `kUint16`   | |
| 6    | `kInt32`    | |
| 7    | `kUint32`   | |
| 8    | `kInt64`    | |
| 9    | `kUint64`   | |
| 10   | `kInt128`   | |
| 11   | `kUint128`  | |
| 12   | `kFloat32`  | |
| 13   | `kFloat64`  | |
| 14   | `kString`   | length-delimited when `V=0` |
| 15   | `kBytes`    | placeholder |
| 16   | `kMessage`  | |
| 17   | `kList`     | |
| 18   | `kSet`      | |
| 19   | `kMap`      | |
| 20–31 | reserved   | |

## Notes

- Tags are always 4 bytes; there is no varint compression of the **tag word** itself.
- Unknown fields: retain the full 4-byte tag plus any payload required by `I` / `V` / `type`
  so a later serialize can write them back unchanged.
- Per-type payload layouts will be specified alongside the wire serializer / deserializer.

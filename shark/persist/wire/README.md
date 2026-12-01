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
| `V` (varint)    | `[10]`    | 1     | Payload encoding mode when `I == 0` (reserved; **v1 always writes `V = 0`**). |
| `type`          | `[15:11]` | 5     | Logical / physical kind (0–31). |
| `field_number`  | `[31:16]` | 16    | Schema field id (`uint16_t`). |

Byte order on the wire (address increasing left → right):

```text
  +------+------+------+------+
  |  b0  |  b1  |  b2  |  b3  |   little-endian uint32
  +------+------+------+------+
     ^LSB                  MSB^
```

### Set flag (`S`) vs omission

| Situation                         | On the wire                         |
|-----------------------------------|-------------------------------------|
| Field never written               | No tag for that `field_number`      |
| Explicit empty / NULL             | Tag present, `S == 0`, no payload   |
| Field has a value                 | Tag present, `S == 1`               |

### Inline (`I`) and varint (`V`)

| `S` | `I` | `V` | Meaning (v1) |
|-----|-----|-----|--------------|
| 0   | *   | *   | Explicit NULL; no payload. |
| 1   | 1   | 0   | Value in `inline_value` (bool / int8 / uint8). |
| 1   | 0   | 0   | Fixed-width or length-delimited payload after the tag. |
| 1   | 0   | 1   | Reserved (varint); **not produced by v1 writers**. |

## v1 payload rules

v1 does **not** use varint or zigzag. Integers are either inline (1-byte kinds) or
fixed little-endian widths.

| Type | `I` | Payload when `S == 1` |
|------|-----|------------------------|
| bool / int8 / uint8 | 1 | none (`inline_value`) |
| int16 / uint16 | 0 | 2 bytes LE |
| int32 / uint32 / float32 | 0 | 4 bytes LE |
| int64 / uint64 / float64 | 0 | 8 bytes LE |
| int128 / uint128 | 0 | 16 bytes LE |
| string / bytes | 0 | **u32 LE length** + raw bytes |
| message | 0 | **u32 LE length** + child wire bytes |
| list / set / map | 0 | **u32 LE length** + element stream |
| enum | follows underlying integer | same as that integer |

`WireType` and schema `PhysicalType` differ for struct/message (`STRUCT=15` vs
`kMessage=16`); encoding uses an explicit mapping (`wire_plan.h`).

### Length-delimited layout

```text
  |<---- 4-byte tag ---->|<-- u32 LE len -->|<----- len bytes ----->|
  +----------------------+------------------+-----------------------+
  | field|type|V=0|S=1|I=0|   body size     |  string / msg / list  |
  +----------------------+------------------+-----------------------+
```

`len` is the number of **following content bytes**, not element count.

## Containers

Inside a list/set/map body, elements have **no field tag**. Encoding matches the
field value with the outer tag stripped:

| Element kind | On the wire |
|--------------|-------------|
| bool / int8 / uint8 | 1 raw byte |
| fixed integer / float | N-byte LE |
| string / bytes / message / nested list|set|map | u32 LE length + content |
| map entry | `key_payload` then `value_payload` |

## Sizing (`Serializer::measure`)

Wire `measure` walks the same encode path as `serialize` (via TypeInfo-driven
`Message::serialize`) and sums:

```text
per written field: 4 (tag) + payload bytes (0 if inline; N if fixed; 4+body if len-delimited)
+ unknown field raw blobs (already full tag+payload)
```

Nested message/list fields: `body = measure(child)` then on write
`write_u32(body)` + serialize child (two passes, no body copy buffer).

## WireType (5-bit placeholders)

Helpers: `shark/persist/wire/wire_tag.h` (`shark::wire::WireTag`).

| Code | Name        | Notes |
|------|-------------|-------|
| 0    | `kVoid`     | placeholder |
| 1    | `kBool`     | v1: `I=1` |
| 2    | `kInt8`     | v1: `I=1` |
| 3    | `kUint8`    | v1: `I=1` |
| 4    | `kInt16`    | fixed 2 |
| 5    | `kUint16`   | fixed 2 |
| 6    | `kInt32`    | fixed 4 |
| 7    | `kUint32`   | fixed 4 |
| 8    | `kInt64`    | fixed 8 |
| 9    | `kUint64`   | fixed 8 |
| 10   | `kInt128`   | fixed 16 |
| 11   | `kUint128`  | fixed 16 |
| 12   | `kFloat32`  | fixed 4 |
| 13   | `kFloat64`  | fixed 8 |
| 14   | `kString`   | length-delimited |
| 15   | `kBytes`    | length-delimited |
| 16   | `kMessage`  | length-delimited |
| 17   | `kList`     | length-delimited |
| 18   | `kSet`      | length-delimited |
| 19   | `kMap`      | length-delimited |
| 20–31 | reserved   | |

## Notes

- Tags are always 4 bytes; the tag word itself is never varint-compressed.
- Unknown fields: retain the full 4-byte tag plus any payload so serialize can
  write them back unchanged.
- Future versions may enable `V=1` / zigzag via serializer options; v1 writers
  keep `V=0` and fixed/inline only.

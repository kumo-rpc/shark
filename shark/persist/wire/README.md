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
| `inline_value`  | `[7:0]`   | **8 bits** | When `I == 1`: scalar value, or length of a short length-delimited body (0–255). Ignored when `I == 0`. |
| `I` (inline)    | `[8]`     | 1     | See encode rules below. |
| `S` (set)       | `[9]`     | 1     | Presence relative to SQL-style NULL. |
| `V` (varint)    | `[10]`    | 1     | Reserved for a later varint pass; **current writers always set `V = 0`**. |
| `type`          | `[15:11]` | 5     | Logical kind (kept even when value is inlined). |
| `field_number`  | `[31:16]` | 16    | Schema field id (`uint16_t`). |

**Rule:** whenever `I == 1`, writers must set `V == 0` (inline path is never varint-compressed).

### Set flag (`S`) vs omission

| Situation                         | On the wire                         |
|-----------------------------------|-------------------------------------|
| Field never written               | No tag for that `field_number`      |
| Explicit empty / NULL             | Tag present, `S == 0`, no payload   |
| Field has a value                 | Tag present, `S == 1`               |

### Inline (`I`) and varint (`V`)

| `S` | `I` | `V` | Meaning |
|-----|-----|-----|---------|
| 0   | *   | *   | Explicit NULL; no payload. |
| 1   | 1   | 0   | Inline: see payload rules (`inline_value` holds value or short length). |
| 1   | 0   | 0   | Fixed-width or `u32` length-delimited payload after the tag. |
| 1   | 0   | 1   | Reserved (varint); **not used in this stage**. |

## Payload rules (current writers)

`type` in the tag is always the **logical** type. Whether a field is inlined depends on the **value** (integers) or **body size** (length-delimited).

| Case | `I` | `V` | `inline_value` | Following payload |
|------|-----|-----|----------------|-------------------|
| bool / int8 / uint8 | 1 | 0 | value | none |
| any integer whose value fits signed `[-128,127]` or unsigned `[0,255]` | 1 | 0 | 8-bit two's complement or raw byte | none; decoder widens using `type` |
| integer that does not fit 8 bits | 0 | 0 | 0 | fixed LE 2/4/8/16 (by logical width) |
| float32 / float64 | 0 | 0 | 0 | fixed 4 / 8 |
| string / bytes / message / list / set / map with `body_len ≤ 255` | 1 | 0 | **`body_len` as u8** | exactly `body_len` bytes (**no** `u32` length) |
| same kinds with `body_len > 255` | 0 | 0 | 0 | **u32 LE length** + body |
| enum | same as underlying integer | | | |

```text
  Small string/message (len=2):

  |<---- 4-byte tag I=1 ---->|<-- 2 bytes -->|
  +--------------------------+---------------+
  | ... inline_value=2       |     body      |
  +--------------------------+---------------+

  Large length-delimited (len>255):

  |<---- 4-byte tag I=0 ---->|<-- u32 LE -->|<-- body -->|
  +--------------------------+--------------+------------+
```

`body_len` is the number of **content bytes**, not element count.

## Containers

Inside a list/set/map body, elements have **no field tag**. Element encoding for this
stage: bool/i8/u8 → 1 byte; other integers/floats → fixed width; nested
string/message/list → `u32` + content (field-level short-inline applies only to
**tagged** fields).

## Sizing (`Serializer::measure`)

Same decisions as `serialize`:

```text
per written field: 4 (tag)
  + 0 if scalar inline
  + N if fixed N
  + body_len if short length-delimited inline
  + 4 + body_len if u32 length-delimited
+ unknown field raw blobs
```

## WireType (5-bit)

| Code | Name | Notes |
|------|------|-------|
| 0 | `kVoid` | |
| 1 | `kBool` | often inline |
| 2–3 | `kInt8` / `kUint8` | always inline |
| 4–11 | wider integers | inline if value fits 8 bits; else fixed |
| 12–13 | floats | fixed |
| 14–19 | string/bytes/message/list/set/map | short body → inline length |

Helpers: `wire_tag.h`, `wire_plan.h`, `wire_decide.h`.

## Notes

- Tags are always 4 bytes.
- Unknown fields: retain full tag + payload for round-trip.
- Varint (`V=1`) is intentionally out of scope for this stage.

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
                                         |         +----------- V: width flag
                                         +--------------------- logical / physical kind
```

| Field           | Bits      | Width | Meaning |
|-----------------|-----------|-------|---------|
| `inline_value`  | `[7:0]`   | **8 bits** | Meaning depends on `I` / `V` (see below). |
| `I` (inline)    | `[8]`     | 1     | Value or short length lives in the tag. |
| `S` (set)       | `[9]`     | 1     | Presence relative to SQL-style NULL. |
| `V` (width)     | `[10]`    | 1     | When `I == 0`: payload width is carried in `inline_value`. **Not** protobuf varint. |
| `type`          | `[15:11]` | 5     | Logical kind (kept even when value is inlined or width-downgraded). |
| `field_number`  | `[31:16]` | 16    | Schema field id (`uint16_t`). |

**Rules:**

- Whenever `I == 1`, writers must set `V == 0`.
- `V` never means LEB128/zigzag. It only selects the **width-in-tag** payload mode.

### `inline_value` by mode

| `I` | `V` | `inline_value` |
|-----|-----|----------------|
| 1   | 0   | Scalar value (≤8 bit), or short length-delimited `body_len` (0–255). |
| 0   | 0   | Unused (writers set 0). Decoder ignores it. |
| 0   | 1   | Payload byte count `N` (1–255). Decoder reads exactly `N` bytes after the tag. |

### Set flag (`S`) vs omission

| Situation                         | On the wire                         |
|-----------------------------------|-------------------------------------|
| Field never written               | No tag for that `field_number`      |
| Explicit empty / NULL             | Tag present, `S == 0`, no payload   |
| Field has a value                 | Tag present, `S == 1`               |

### Inline (`I`) and width (`V`)

| `S` | `I` | `V` | Meaning |
|-----|-----|-----|---------|
| 0   | *   | *   | Explicit NULL; no payload. |
| 1   | 1   | 0   | Inline: value or short length in `inline_value`. |
| 1   | 0   | 0   | Fixed full-width (or `u32` length-delimited) payload; `inline_value` unused. |
| 1   | 0   | 1   | Width mode: `inline_value = N`, then `N` LE payload bytes; decoder widens using `type`. |
| 1   | 1   | 1   | **Illegal** — writers must not emit this. |

## Payload rules (tagged fields)

`type` in the tag is always the **logical** type. Encoding mode depends on the **value**
(integers) or **body size** (length-delimited).

### Integers (and enum as underlying integer)

Logical widths: int16/uint16 → 2; int32/uint32 → 4; int64/uint64 → 8; int128/uint128 → 16.
bool / int8 / uint8 are always `I=1` (no payload).

| Prefer | `I` | `V` | `inline_value` | Payload |
|--------|-----|-----|----------------|---------|
| value fits signed `[-128,127]` or unsigned `[0,255]` | 1 | 0 | the 8-bit value | none |
| else, value fits a **smaller** width `N ∈ {2,4,8}` with `N < logical_width` | 0 | 1 | `N` | `N` bytes LE |
| else (needs full logical width) | 0 | 0 | 0 | full logical width LE |

**Fit rules**

- Signed: value must lie in the N-byte two's-complement range
  (`N=2` → `[-32768,32767]`, `N=4` → int32 range, …). Decoder **sign-extends** to the logical type.
- Unsigned: value must be `≤ 2^(8N) - 1`. Decoder **zero-extends**.
- Writers pick the **smallest** allowed `N` that fits. `N = 1` is never emitted as `V=1`
  (that case is `I=1`).
- When the smallest fit is the logical width itself, writers use `I=0,V=0` (not `V=1`
  with `N = logical_width`).

```text
  int32 value=257 (fits int16, not int8):

  |<---- 4-byte tag I=0 V=1 ---->|<-- 2 bytes LE -->|
  +------------------------------+------------------+
  | type=kInt32 inline_value=2   |  0x01 0x01       |
  +------------------------------+------------------+
  Decoder sign/zero-extends 2 bytes → int32 257.
```

### Float / decimal (and other fixed scalars)

Same tag modes exist (`I=0,V=0` fixed, or `I=0,V=1` with `inline_value = N`), but
**writers do not downgrade width**: `N` is always the logical size (float32→4,
float64→8, decimal→its schema width). Current writers use `I=0,V=0` for these
(equivalent on the wire to `V=1` with `N = logical_width`, except the unused
`inline_value` byte).

### Length-delimited (string / bytes / message / list / set / map)

| Case | `I` | `V` | `inline_value` | Following payload |
|------|-----|-----|----------------|-------------------|
| `body_len ≤ 255` | 1 | 0 | `body_len` as u8 | exactly `body_len` bytes (**no** length prefix) |
| `body_len > 255` | 0 | 0 | 0 | **u32 LE length** + body |

```text
  Small string/message (len=2):

  |<---- 4-byte tag I=1 ---->|<-- 2 bytes -->|
  +--------------------------+---------------+
  | ... inline_value=2       |     body      |
  +--------------------------+---------------+

  Large length-delimited (len>255):

  |<---- 4-byte tag I=0 V=0 ---->|<-- u32 LE -->|<-- body -->|
  +------------------------------+--------------+------------+
```

`body_len` is the number of **content bytes**, not element count.
Width mode (`V=1`) is **not** used for length-delimited fields in this stage.

## Containers

Inside a list/set/map body, elements have **no field tag**. Element encoding for this
stage: bool/i8/u8 → 1 byte; other integers/floats → fixed width; nested
string/message/list → `u32` + content (field-level inline / width applies only to
**tagged** fields). Packed / element-level compression is a later stage.

## Sizing (`Serializer::measure`)

Same decisions as `serialize`:

```text
per written field: 4 (tag)
  + 0 if scalar inline (I=1)
  + N if width mode (I=0,V=1, inline_value=N)
  + logical_width if fixed (I=0,V=0) for scalars
  + body_len if short length-delimited inline
  + 4 + body_len if u32 length-delimited
+ unknown field raw blobs
```

## WireType (5-bit)

| Code | Name | Notes |
|------|------|-------|
| 0 | `kVoid` | |
| 1 | `kBool` | always inline |
| 2–3 | `kInt8` / `kUint8` | always inline |
| 4–11 | wider integers | inline → width-downgrade → fixed |
| 12–13 | floats | fixed full width (`V=0`) |
| 14–19 | string/bytes/message/list/set/map | short body → inline length |

Helpers: `wire_tag.h`, `wire_plan.h`, `wire_decide.h`.

## Decode (`WireDeserializer`)

Symmetric to the writer:

- Struct body: loop tags under the current `CodedInputStream` limit (root = until EOF).
- `S=0`: clear presence (`mark(id,false)`), no payload.
- Unknown `field_number`: keep raw `tag + payload` for round-trip.
- `tag.type` must match the schema field wire type.
- `I=1,V=1` is illegal.
- Nested length-delimited: resolve `body_len` (`I=1` inline length or `u32`), `push_limit`, recurse.
- list/set/map: after entering the body limit, read elements sequentially until
  `bytes_until_limit()==0` (no element count). Element rules match the writer
  (scalar = type width; composite = `u32` + data).

Helpers: `wire_tag.h`, `wire_plan.h`, `wire_decide.h`, `wire_deserializer.h`.

## Notes

- Tags are always 4 bytes.
- Unknown fields: retain full tag + payload for round-trip.
- `V` = width flag (downgraded LE payload size in `inline_value`), not protobuf varint.

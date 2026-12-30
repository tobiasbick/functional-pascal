# `Std.Text.Utf8`

Import with `uses Std.Text.Utf8 as Utf8;`.
All functions below are pure. A pure caller can inspect their results and handle malformed input.

| Function | Result |
| --- | --- |
| `BomLength(Bytes)` | 3 if `Bytes` starts with the complete UTF-8 byte order mark (BOM), otherwise 0 |
| `Decode(Bytes)` | `result of (string, DecodeError)` for a complete byte array |
| `DecodeSlice(Bytes, Start, Count)` | `result of (string, DecodeError)` for `Count` bytes starting at `Start` |
| `ValidPrefixLength(Bytes, Start, Count)` | Number of bytes in complete, valid scalars before the first malformed or truncated sequence in the slice |
| `DecodeAt(Bytes, Offset)` | `result of (Scalar, DecodeError)` for one scalar at a zero-based byte offset |

`Scalar.CodePoint` is the Unicode scalar value. `Scalar.NextOffset` is the
zero-based byte position after it. `DecodeError.InvalidSequence(Offset)`
reports an invalid byte structure or an offset outside the input.
`DecodeError.InvalidScalar(Offset)` reports a sequence that passes the byte
structure check but is overlong, encodes a surrogate, or exceeds U+10FFFF.
A UTF-8 BOM decodes to U+FEFF like any other scalar.
Use `BomLength` to decide where to start reading. The function leaves the input unchanged.
The [JSON reader](json.md) accepts a leading mark. [JSON Lines](json/lines.md) rejects one.
For `DecodeSlice`, error offsets start at zero at the start of the slice.
Bytes after the slice cannot complete a truncated sequence.
`ValidPrefixLength` checks the same slice without constructing a string.
It returns `Count` when all bytes are valid. Otherwise, add `Start` to the result to locate the first invalid sequence.

Assemble text with [`Std.Text.Builder`](builder.md). Parse a JSON document
with [`Std.Text.Json`](json.md).

Source [Std.Text.Utf8](../../../../src/fpas/std/text/utf8.fpas).
The [UTF-8 tests](../../../../tests/fpas/std/text/utf8.fpas) check scalar boundaries and error offsets.

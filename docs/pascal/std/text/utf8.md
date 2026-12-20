# `Std.Text.Utf8`

Import with `uses Std.Text.Utf8 as Utf8;`.

| Function | Result |
| --- | --- |
| `Decode(Bytes)` | `result of (string, DecodeError)` for a complete byte array |
| `DecodeSlice(Bytes, Start, Count)` | `result of (string, DecodeError)` for `Count` bytes starting at `Start` |
| `DecodeAt(Bytes, Offset)` | `result of (Scalar, DecodeError)` for one scalar at a zero-based byte offset |

`Scalar.CodePoint` is the Unicode scalar value. `Scalar.NextOffset` is the
zero-based byte position after it. `DecodeError.InvalidSequence(Offset)`
reports an invalid byte structure or an offset outside the input.
`DecodeError.InvalidScalar(Offset)` reports a sequence that passes the byte
structure check but is overlong, encodes a surrogate, or exceeds U+10FFFF.
A UTF-8 BOM decodes to U+FEFF like any other scalar.
For `DecodeSlice`, error offsets start at zero at the start of the slice.
Bytes after the slice cannot complete a truncated sequence.

Assemble text with [`Std.Text.Builder`](builder.md). Parse a JSON document
with [`Std.Text.Json`](json.md).

Source [Std.Text.Utf8](../../../../src/fpas/std/text/utf8.fpas).
The [UTF-8 tests](../../../../tests/fpas/std/text/utf8.fpas) check scalar boundaries and error offsets.

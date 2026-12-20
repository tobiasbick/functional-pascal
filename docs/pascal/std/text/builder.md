# `Std.Text.Builder`

Import with `uses Std.Text.Builder as Builder;`. Create a `Builder.Buffer`
with `Builder.Empty()`. Append strings in order with
`Builder.Append(var Buffer, Text)` and get the combined string with
`Builder.Finish(Buffer)`. Appending an empty string leaves the buffer as
it was. `Finish` reads the buffer, so you can keep appending afterwards.

Copy a buffer to keep a snapshot. Later appends change only the selected buffer.
The buffer keeps references to nonempty strings. When you need the full text, call `Finish` once after the loop.
For long sequences, `Finish` collects UTF-8 bytes and decodes the complete result.

Use [`Std.Text.Utf8`](utf8.md) to decode bytes and [`Std.Text.Json`](json.md)
to parse a JSON document.

## Verification

The [builder tests](../../../../tests/fpas/std/text/builder.fpas) cover empty strings, repeated reads, snapshots, Unicode text and embedded zero bytes.

Source [Std.Text.Builder](../../../../src/fpas/std/text/builder.fpas).

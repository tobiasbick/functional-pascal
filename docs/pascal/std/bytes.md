# Std.Bytes

Import with `uses Std.Bytes as Bytes;`.
To read and write checked multi-byte fields, use [Std.Bytes.Binary](bytes/binary.md).
To find a delimiter in a byte array, use [Std.Bytes.Scan](bytes/scan.md).
For a non-cryptographic checksum of a byte range or stream, use [Std.Bytes.Xxh64](bytes/xxh64.md).
Create a buffer with `Empty()`. Use `Append` to add one byte and `AppendBytes`
to add all bytes from an array. `Reserve(var Data, Count)` records the planned
capacity. The buffer allocates storage as bytes arrive. Pass a capacity from
zero through `MaxLength` bytes. The buffer holds up to `MaxLength` bytes.

`Length` counts bytes. `Get` and `Set` take zero-based byte indices smaller
than `Length`.
`Pop` removes the last byte and returns it as an `option`.
`Finish` returns an `array of uint8` in insertion order.
All byte values, including zero, pass through unchanged.

Use `Join(Parts)` to combine an array of byte arrays in order.
The sum of their lengths must be at most `MaxLength`.
For three or more parts, `Join` computes the total size once and fills one array.
The [copy routine](../../../src/fpas/std/bytes/blocks.fpasm) transfers 16 bytes at a time and copies the remaining bytes individually.

The buffer stores bytes in an `array of uint8`. `AppendBytes` adds a block
directly to the array. After `Pop`, the next append can reuse the vacant slots.
`Finish` returns the array when all slots are in use. Otherwise it returns the
occupied prefix.

Copy the buffer or call `Finish` to take a snapshot. Later changes to the
buffer, the input array or the returned array keep the other values intact.

- [Std.Bytes source](../../../src/fpas/std/bytes.fpas)
- [Byte buffer tests](../../../tests/fpas/std/collections/bytes.fpas)

## Fragmented lines

The [line buffer](../../../src/fpas/std/bytes/chunks.fpas) combines fragments for [stream input](io/streams.md) and [server-sent events](net/http/sse.md).
It merges pairs of fragments, then pairs of those groups.
Each byte participates in at most one merge per level.
When the line ends, the reader joins the remaining groups in arrival order.

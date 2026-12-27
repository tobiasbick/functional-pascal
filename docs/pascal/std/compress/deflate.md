# Shared DEFLATE decoder

[`Std.Compress.Gzip`](gzip.md) and [`Std.Graphics.Png`](../graphics/png.md) use the same private
[DEFLATE](https://www.rfc-editor.org/rfc/rfc1951.html) decoder. Each format checks its own header and trailer.

| Caller | History limit | End of input |
| --- | --- | --- |
| gzip | 32768 bytes per member | Read the little-endian CRC-32 and size. Another member can follow. |
| [zlib](https://www.rfc-editor.org/rfc/rfc1950.html) in PNG | 256 to 32768 bytes from the header | Read one big-endian Adler-32 checksum. Reject trailing bytes. |

## Block boundaries

`Start(WindowBytes)` sets the maximum distance for one stream.
`Feed` reads from the supplied byte position and writes into an empty output array.
It handles stored blocks, fixed Huffman tables and dynamic Huffman tables.
A partial code preserves its pending bits and the current decode step for the next chunk.

The decoder checks the remaining output limit before it appends a literal, a stored range or a match.
Stop at the end of the last block and leave the byte position at the wrapper trailer.
The gzip caller subtracts all previous output from the stream budget.
The PNG caller requires the exact number of filtered bytes for the image.

## Huffman symbols and matches

The decoder builds a lookup table for literal and length codes of up to nine bits.
It uses at most 512 entries of 16 bits each (1 KiB).
The low four bits give the code width. The remaining bits give the symbol.
An entry can match only when the buffer contains all bits of the code.
The decoder reads another byte only when necessary. This keeps the trailer available to the caller.
For longer codes and unused prefixes, the decoder checks the full canonical code, up to 15 bits.

After it reads a distance, the decoder checks the available history and the window limit.
It grows the output buffer only if the entire match does not fit.
It copies forward from the previous chunk and then from the current output.
This permits a match to read bytes that it wrote earlier in the same call.

See the [gzip tests](gzip.md#tests) and the [complete PNG and gzip measurements](../../program-structure/compiler/fpasm-ranges.md#complete-sdk-workloads).

## PNG wrapper

Accept method 8 with a valid window code. The two header bytes as a big-endian integer must be divisible by 31.
Reject preset dictionaries. Start Adler-32 with 1 and 0, and reduce both sums modulo 65521.
Check the checksum over the uncompressed rows, including their filter bytes.
The [PNG chunk checks](../graphics/png.md#validation) use the same CRC-32 polynomial as gzip, with a separate state per chunk.

## Source

- [CRC-32 byte table](../../../../src/fpas/std/compress/crc32.fpas)
- [Sliding history](../../../../src/fpas/std/compress/deflate/history.fpas)
- [Canonical codes](../../../../src/fpas/std/compress/deflate/huffman.fpas)
- [Incremental decoder](../../../../src/fpas/std/compress/deflate/inflate.fpas)
- [Bounded zlib wrapper](../../../../src/fpas/std/compress/zlib.fpas)

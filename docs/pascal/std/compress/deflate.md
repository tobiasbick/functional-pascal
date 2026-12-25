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
A match can read bytes that it wrote earlier in the same call.
Reject a reference beyond available history or beyond the distance limit.

Check the remaining output limit before appending a literal, a stored range or a match.
Stop at the end of the last block and leave the byte position at the wrapper trailer.
The gzip caller subtracts all previous output from the stream budget.
The PNG caller requires the exact number of filtered bytes for the image.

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

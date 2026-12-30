# Std.Compress.Deflate

`Std.Compress.Deflate` encodes and decodes raw [RFC 1951](https://www.rfc-editor.org/rfc/rfc1951.html) DEFLATE streams.
[`Std.Compress.Gzip`](gzip.md), [`Std.Compress.Zlib`](zlib.md), and [`Std.Graphics.Png`](../graphics/png.md) share the same encoder and decoder units.

| Caller | History limit | End of input |
| --- | --- | --- |
| Raw `Std.Compress.Deflate` | 256 to 32768 bytes from `DecoderOptions` | Stop at the final block. Strict one-shot calls reject trailing bytes. |
| [`Std.Compress.Gzip`](gzip.md) | 32768 bytes per member | Read the little-endian CRC-32 and size. Another member can follow. |
| [`Std.Compress.Zlib`](zlib.md) | 256 to 32768 bytes from the header | Read one big-endian Adler-32 checksum. Reject trailing bytes. |

## One-shot compression

Use `Compress(Data)` or `CompressWith(Data, Options)` to encode one byte array.
Use `Decompress(Data, MaxOutputBytes)` or `DecompressWith(Data, Options)` to decode one strict raw DEFLATE stream.
One-shot decoders require the final block and reject both truncation and trailing bytes.

```pascal
program RoundTripDeflate;

uses Std.Compress.Deflate as Deflate;
uses Std.Console as Console;
uses Std.Text.Utf8 as Utf8;

begin
  const Packed: array of uint8 := Deflate.Compress('Hello, deflate!'.ToUtf8Bytes()).Unwrap();
  const Plain: array of uint8 := Deflate.Decompress(Packed, 1024).Unwrap();
  Console.WriteLn(Utf8.Decode(Plain).Unwrap());
end;

end program;

```

## Streaming decoding

Start a decoder with `StartDecoder(Options)`.
`StartDecoder` checks that `WindowBytes` is in `256..32768`, `MaxStepOutputBytes >= 1`, and `MaxWorkingBytes >= 0`.
Call `DecodeStep(var State, Input)` to advance decoding.
Each call returns a `StepResult` with `Status`, `Consumed`, and `Output`.

| `StepStatus` | Meaning |
| --- | --- |
| `NeedInput` | Supply more input bytes starting after `Consumed`. |
| `NeedOutput` | Consume `Output` and call `DecodeStep` again with the unconsumed input. |
| `Completed` | The final block completed. `Consumed` gives the first unconsumed trailer byte index. |

Use `TotalOutput(State)` to read cumulative emitted bytes.
Use `WorkingBytes(State)` to read the current window and table footprint in bytes.
Call `FinishDecoder(var State)` after `Completed` to close the decoder.
A zero `MaxOutputBytes` budget (`Some(0)`) succeeds on empty streams.

## Streaming encoding

Start an encoder with `StartEncoder(Options)`.
Select `CompressionMode.Default` for Fixed Huffman LZ77 blocks or `CompressionMode.Stored` for uncompressed stored blocks.
Call `EncodeChunk(var State, Input)` for each plaintext chunk.
Call `FinishEncoder(var State)` to emit the final block and flush remaining bits.
Set `EncoderOptions.MaxOutputBytes` to cap compressed output bytes.

## Block boundaries and memory

The decoder handles stored, fixed Huffman, and dynamic Huffman blocks.
It builds a 9-bit prefix lookup table of at most 512 entries (1 KiB) for literal and length codes.
The decoder reads another input byte only when buffered bits cannot resolve the current symbol.
When a step hits `MaxStepOutputBytes`, pending literal bytes and match state stay in `State` until the next call.
Before retaining tables or history bytes, the decoder checks `MaxWorkingBytes` independently of `MaxOutputBytes`.

## Errors

| `DeflateError` | Cause |
| --- | --- |
| `InvalidOption` | `WindowBytes`, `MaxStepOutputBytes`, or `MaxWorkingBytes` is out of range |
| `InvalidStream` | A block header, stored length, Huffman code, or back-reference distance is invalid |
| `Truncated` | Input ended before the final block completed |
| `TrailingBytes` | Extra bytes followed the final block in strict one-shot mode |
| `OutputLimit` | Encoded or decoded output exceeded `MaxOutputBytes` |
| `MemoryLimit` | Sliding window and Huffman tables exceeded `MaxWorkingBytes` |
| `InvalidState` | The encoder or decoder is already closed or failed |

## Tests

The [DEFLATE unit tests](../../../../tests/fpas/std/compress/deflate.fpas) test stored, fixed, and dynamic fixtures, 1-byte splits, and `NeedOutput` resumption.
They also check zero output budgets, exact unconsumed trailer indices, truncation, trailing bytes, working memory limits, and both encoder modes.

## Source

- [Public DEFLATE unit](../../../../src/fpas/std/compress/deflate.fpas)
- [CRC-32 byte table](../../../../src/fpas/std/compress/crc32.fpas)
- [Sliding history](../../../../src/fpas/std/compress/deflate/history.fpas)
- [Canonical codes](../../../../src/fpas/std/compress/deflate/huffman.fpas)
- [Incremental encoder](../../../../src/fpas/std/compress/deflate/encode.fpas)
- [Incremental decoder](../../../../src/fpas/std/compress/deflate/inflate.fpas)
- [DEFLATE unit tests](../../../../tests/fpas/std/compress/deflate.fpas)
- [Public zlib wrapper](zlib.md)

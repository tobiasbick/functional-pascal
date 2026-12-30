# Std.Compress.Zlib

`Std.Compress.Zlib` encodes and decodes dictionary-free [RFC 1950](https://www.rfc-editor.org/rfc/rfc1950.html) zlib streams.
It builds on [`Std.Compress.Deflate`](deflate.md) for block encoding, block decoding, bounded step output, and working memory limits.
[`Std.Graphics.Png`](../graphics/png.md) calls `DecompressExact` to validate image streams.

## One-shot compression

Use `Compress(Data)` or `CompressWith(Data, Options)` to produce one zlib stream with a 2-byte header and a 4-byte Adler-32 trailer.
Use `Decompress(Data, MaxOutputBytes)` or `DecompressWith(Data, Options)` to decode one strict zlib stream.
Use `DecompressExact(Data, ExpectedSize)` when the caller requires an exact decoded byte count.

```pascal
program RoundTripZlib;

uses Std.Compress.Zlib as Zlib;
uses Std.Console as Console;
uses Std.Text.Utf8 as Utf8;

begin
  const Packed: array of uint8 := Zlib.Compress('Hello, zlib!'.ToUtf8Bytes()).Unwrap();
  const Plain: array of uint8 := Zlib.DecompressExact(Packed, 12).Unwrap();
  Console.WriteLn(Utf8.Decode(Plain).Unwrap());
end;

end program;

```

## Streaming API

| Routine | Behavior |
| --- | --- |
| `StartDecoder(Options)` | Validate options and start an incremental zlib decoder |
| `DecodeStep(var State, Input)` | Advance decoding and return `Deflate.StepResult` |
| `FinishDecoder(var State)` | Verify completion and close the decoder |
| `TotalOutput(State)` | Return cumulative decoded bytes |
| `WorkingBytes(State)` | Return current DEFLATE window and table bytes |
| `StartEncoder(Options)` | Start an incremental zlib encoder |
| `EncodeChunk(var State, Input)` | Emit header once and encode one plaintext chunk |
| `FinishEncoder(var State)` | Emit final DEFLATE block and big-endian Adler-32 trailer |

When `DecodeStep` returns `Deflate.StepStatus.Completed`, `Consumed` points to the first byte after the Adler-32 trailer.
Strict one-shot helpers reject truncation, trailing bytes, and Adler-32 mismatches.

## Header and Adler-32 validation

The decoder requires compression method `CM = 8`, window code `CINFO <= 7` (256 to 32768 bytes), and `(CMF * 256 + FLG) mod 31 = 0`.
It rejects preset dictionaries (`FDICT = 1`) with `ZlibError.PresetDictionaryUnsupported` before decoding payload bytes.
Use `Adler32Init()`, `Adler32Update(Current, Data)`, and `Adler32UpdateRange(Current, Data, Start, Past)` for incremental Adler-32 checksums.
Adler-32 starts at `1` (`s1 = 1, s2 = 0`) and reduces both sums modulo `65521`.

## Errors

| `ZlibError` | Cause |
| --- | --- |
| `InvalidOption` | `MaxStepOutputBytes < 1` or `MaxWorkingBytes < 0` |
| `InvalidHeader` | `CM`, `CINFO`, or `FCHECK` is invalid |
| `PresetDictionaryUnsupported` | The header sets `FDICT = 1` |
| `InvalidStream` | The embedded DEFLATE payload is invalid |
| `InvalidChecksum` | The big-endian Adler-32 trailer does not match |
| `Truncated` | Input ended before the header, payload, and trailer completed |
| `TrailingBytes` | Extra bytes followed the trailer in strict one-shot mode |
| `OutputLimit` | Encoded or decoded output exceeded `MaxOutputBytes` |
| `MemoryLimit` | Working memory exceeded `MaxWorkingBytes` |
| `SizeMismatch` | `DecompressExact` decoded fewer bytes than `ExpectedSize` |
| `InvalidState` | The encoder or decoder is already closed or failed |

## Tests

The [zlib unit tests](../../../../tests/fpas/std/compress/zlib.fpas) check Adler-32 vectors, Python `zlib` fixtures, 1-byte chunk splits, and `NeedOutput` resumption.
They also test preset dictionary rejection, invalid headers, checksum mismatches, truncation, trailing bytes, exact sizes, and working memory limits.

## Source

- [Public zlib unit](../../../../src/fpas/std/compress/zlib.fpas)
- [Shared DEFLATE unit](deflate.md)
- [Zlib unit tests](../../../../tests/fpas/std/compress/zlib.fpas)

# Std.Compress.Gzip

`Std.Compress.Gzip` encodes and decodes RFC 1952 gzip streams and RFC 1951
DEFLATE payloads in pure FPAS. Use the one-shot helpers for bounded byte
arrays, or use `Decoder` and `Encoder` to process chunks incrementally.

## One-shot compression

Use `Compress(Data)` to produce a single gzip member from `Data`. Use
`Decompress(Data, MaxOutputBytes)` to decode one or more concatenated gzip
members while enforcing a decoded output limit.

```pascal
program RoundTripGzip;

uses Std.Compress.Gzip as Gzip;
uses Std.Console as Console;
uses Std.Text.Utf8 as Utf8;

begin
  const Compressed: array of uint8 := Gzip.Compress('Hello, gzip!'.ToUtf8Bytes()).Unwrap();
  const Plain: array of uint8 := Gzip.Decompress(Compressed, 1024).Unwrap();
  Console.WriteLn(Utf8.Decode(Plain).Unwrap());
end;

end program;

```

## Streaming decoding and encoding

Start an incremental decoder with `StartDecoder(Options)`. Feed compressed
input chunks with `DecodeChunk(var State, Input)`. Each call returns the
plaintext bytes decoded so far using a bounded 32 KiB sliding window.
Call `FinishDecoder(var State)` after the final input chunk to verify the
member trailer and confirm that no partial member remains.

Use `DecodeStep(var State, Input, var Pos, MaxBytes)` to limit each output block.
Start `Pos` at zero for each input chunk. Each call updates `Pos` and returns at most `MaxBytes` plaintext bytes.
Pass a positive limit. Repeat with the same chunk until the result is empty, even when `Pos = Input.Length()`.
The [stream adapter](streams.md) follows this rule and drains output before it reads another block.

`Decoder` supports stored, fixed Huffman, and dynamic Huffman DEFLATE blocks.
An empty dynamic block can use a single one-bit end-of-block code.
If the distance alphabet contains one symbol, its code must use one bit.
See [RFC 1951, section 3.2.7](https://www.rfc-editor.org/rfc/rfc1951#section-3.2.7).
The decoder accepts optional `FEXTRA`, `FNAME`, `FCOMMENT`, and `FHCRC` header fields
and decodes concatenated gzip members. `DecoderOptions.MaxOutputBytes` limits
the cumulative decoded output across all members. Pass `None` to disable the
limit for unbounded streams.

Start an incremental encoder with `StartEncoder()`. Feed plaintext chunks with
`EncodeChunk(var State, Input)`. Each non-empty call emits a complete DEFLATE
block so a peer can decode chunks before the stream ends. Call
`FinishEncoder(var State)` to emit the final block and the CRC-32 and ISIZE
trailer.

| Routine | Behavior |
| --- | --- |
| `Compress(Data)` | Compress `Data` into one gzip member |
| `Decompress(Data, MaxOutputBytes)` | Decode `Data` with a cumulative output cap |
| `StartDecoder(Options)` | Create a fresh incremental decoder |
| `DecodeChunk(var State, Input)` | Decode available bytes from `Input` |
| `FinishDecoder(var State)` | Verify completion and close the decoder |
| `StartEncoder()` | Create a fresh incremental encoder |
| `EncodeChunk(var State, Input)` | Emit compressed bytes for one plaintext chunk |
| `FinishEncoder(var State)` | Emit the final DEFLATE block and gzip trailer |

## Errors

| Error | Condition |
| --- | --- |
| `InvalidHeader` | The gzip header magic, method, flags, or header CRC is invalid |
| `InvalidStream` | The DEFLATE block framing, Huffman code, or back-reference distance is invalid |
| `InvalidChecksum` | The payload CRC-32 does not match the member trailer |
| `InvalidLength` | The uncompressed length mod 2^32 does not match the member trailer |
| `Truncated` | Input ended before a complete gzip member and trailer arrived |
| `OutputLimit` | Decoded output exceeded `MaxOutputBytes` |
| `InvalidState` | The encoder or decoder is already finished or failed |

## Tests

The [gzip unit tests](../../../../tests/fpas/std/compress/gzip.fpas) cover stored blocks and both Huffman formats.
One dynamic block uses all code lengths from 1 to 15 bits.
The tests split it into chunks of 1 to 15 bytes and check the result, the output limit and the next member.
An invalid one-bit code must fail even if the trailer has not arrived.

## Source

- [Public gzip unit](../../../../src/fpas/std/compress/gzip.fpas)
- [Shared CRC-32, history, Huffman tables and DEFLATE decoder](deflate.md)
- [Incremental DEFLATE encoder](../../../../src/fpas/std/compress/deflate/encode.fpas)

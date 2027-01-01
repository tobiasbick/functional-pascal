# Std.Compress.Zstd

`Std.Compress.Zstd` encodes and decodes RFC 8878 Zstandard streams in pure FPAS.
Use one-shot routines for bounded byte arrays, or use `Decoder` and `Encoder`
to process data incrementally.

## One-shot compression

Use `Compress(Data)` to encode `Data` into one Zstandard frame with default
options. Use `CompressWith(Data, Options)` to select block mode, checksums,
content size headers, maximum block size, or output limits.

Use `Decompress(Data, MaxOutputBytes)` to decode one or more concatenated
frames while enforcing an output limit. Use `DecompressWith(Data, Options)` to
configure window, frame, table, and skippable-frame limits.

```pascal
program RoundTripZstd;

uses Std.Compress.Zstd as Zstd;
uses Std.Console as Console;
uses Std.Text.Utf8 as Utf8;

begin
  const Compressed: array of uint8 := Zstd.Compress('Hello, zstd!'.ToUtf8Bytes()).Unwrap();
  const Plain: array of uint8 := Zstd.Decompress(Compressed, 1024).Unwrap();
  Console.WriteLn(Utf8.Decode(Plain).Unwrap());
end;

end program;

```

## Streaming decoder

Start an incremental decoder with `StartDecoder(Options)`. Feed compressed
chunks with `DecodeStep(var State, Input)`. Each call returns a `StepResult`
containing `Status`, `Consumed`, and `Output`. Call `FinishDecoder(var State)`
after the last chunk to confirm that the final frame ended cleanly.

The decoder supports these features.

- Frame magic `$FD2FB528` and skippable frames `$184D2A50..$184D2A5F`.
- Raw (`0`), RLE (`1`), and compressed (`2`) blocks.
- Raw (`0`), RLE (`1`), Huffman-compressed (`2`), and treeless (`3`) literals
  in both 1-stream and 4-stream layouts.
- Predefined (`0`), RLE (`1`), FSE-compressed (`2`), and repeat (`3`) sequence
  tables with repeat offsets `[1, 4, 8]` and cross-block sliding history.
- Verification of the low 32 bits of the [XXH64 checksum](../bytes/xxh64.md).

The decoder treats advertised `Frame_Content_Size` values as untrusted claims.
It never pre-allocates `Frame_Content_Size` bytes and checks the decoded frame
size at frame end. It rejects unknown dictionary identifiers immediately
before emitting output from that frame.

## Dictionaries

Use `PrepareDictionary(Data, MaxBytes)` to validate a formatted [RFC 8878 dictionary](https://www.rfc-editor.org/rfc/rfc8878.html#section-5).
The [dictionary reader](../../../../src/fpas/std/compress/zstd/dictionary.fpas) checks the byte limit before parsing.
It checks the magic number, nonzero identifier, Huffman and FSE tables, repeat distances and history.
Use `DecoderOptions(Dictionary := Some(Item))` or pass the same item to the [stream adapter](streams.md).
You can share a prepared item across decoders.

Each frame with a matching nonzero identifier starts with a fresh copy of the dictionary state.
The decoder excludes this history from plaintext length and checksum calculations.
Frames without an identifier or with identifier zero start independently.
The decoder does not accept raw history dictionaries.
Use a trusted dictionary source. The identifier selects a dictionary and provides no integrity check.

## Streaming encoder

The encoder writes independent frames. It does not train or apply dictionaries.

Start an incremental encoder with `StartEncoder(Options)`. Feed plaintext
chunks with `EncodeChunk(var State, Input)` and close with
`FinishEncoder(var State)`.

In `CompressionMode.Default`, the encoder splits input into blocks up to
`MaxBlockBytes` (at most 128 KiB). It emits RLE blocks for single-byte blocks,
uses LZ77 hash-chain matching with repeat offsets and cross-block history for
compressible blocks, emits Raw, RLE, or Huffman-compressed literals, uses
predefined or RLE sequence FSE tables, and falls back to Raw blocks when
compression does not shrink the block.

| Routine | Behavior |
| --- | --- |
| `Compress(Data)` | Compress `Data` into one frame with default options |
| `CompressWith(Data, Options)` | Compress `Data` with custom encoder options |
| `Decompress(Data, MaxOutputBytes)` | Decode `Data` with a decoded output cap |
| `DecompressWith(Data, Options)` | Decode `Data` with full decoder options |
| `StartDecoder(Options)` | Create an incremental decoder |
| `DecodeStep(var State, Input)` | Decode available bytes from `Input` |
| `FinishDecoder(var State)` | Verify completion and close the decoder |
| `TotalOutput(State)` | Return cumulative decoded bytes emitted |
| `FramesCompleted(State)` | Return completed Zstandard frames decoded |
| `StartEncoder(Options)` | Create an incremental encoder |
| `EncodeChunk(var State, Input)` | Emit compressed bytes for one plaintext chunk |
| `FinishEncoder(var State)` | Emit the final block and optional checksum |

## Errors

| Error | Condition |
| --- | --- |
| `InvalidOption` | An option value is outside its valid range |
| `InvalidMagic` | The frame magic number is invalid or skippable frames are disabled |
| `InvalidHeader` | The frame header is malformed |
| `ReservedBit` | A reserved header or sequence mode bit is non-zero |
| `DictionaryUnsupported(Id)` | The frame requires a dictionary and the caller supplied none |
| `DictionaryMismatch(Expected, Actual)` | The frame and dictionary have different identifiers |
| `InvalidDictionary` | The dictionary header, tables, repeat distances or history are invalid |
| `DictionaryLimit` | The dictionary exceeds `MaxBytes` |
| `InvalidBlock` | A block header, type, or regenerated size is invalid |
| `InvalidLiterals` | The literals section header, tree, or stream is invalid |
| `InvalidSequences` | The sequences header, FSE table, or bitstream is invalid |
| `InvalidDistance` | A match offset is zero or exceeds frame history or window |
| `InvalidChecksum` | The XXH64 content checksum does not match |
| `ContentSizeMismatch` | The decoded frame size differs from `Frame_Content_Size` |
| `Truncated` | Input ended before a complete frame finished |
| `TrailingBytes` | Extra bytes appeared when concatenation is disabled |
| `WindowLimit` | The frame window exceeded `MaxWindowBytes` |
| `FrameLimit` | The frame count exceeded `MaxFrames` |
| `OutputLimit` | Output exceeded `MaxOutputBytes` |
| `TableLimit` | Temporary FSE, Huffman, or literal buffers exceeded `MaxTableBytes` |
| `SkippableLimit` | A skippable frame exceeded `MaxSkippableBytes` |
| `InvalidState` | The encoder or decoder is already closed or failed |

## Tests

The [Zstandard unit tests](../../../../tests/fpas/std/compress/zstd.fpas)
cover XXH64 vectors, FSE and Huffman round trips, raw, RLE, skippable,
concatenated, and treeless frames, security limits, truncation prefixes, and
compression ratios on repetitive, mixed, and incompressible payloads.

The synthetic dictionary fixture uses libzstd 1.5.7. It has the same license as the tests.
Train a 512-byte dictionary with `ZDICT_trainFromBuffer` on 256 UTF-8 samples without line endings.
For `I` from 0 through 255, use `record={I} name=archive-item group={I mod 7} value={I mod 5} field=measurement`.
Compress sample zero at level 7 with `ZSTD_compress_usingDict`.
The tests store both outputs as Base64 and run without libzstd.

## Source

- [Public Zstandard unit](../../../../src/fpas/std/compress/zstd.fpas)
- [XXH64 checksum](../bytes/xxh64.md)
- [FSE tables and bitstreams](../../../../src/fpas/std/compress/zstd/fse.fpas)
- [Huffman literals codec](../../../../src/fpas/std/compress/zstd/huffman.fpas)
- [Incremental decoder](../../../../src/fpas/std/compress/zstd/decode.fpas)
- [Incremental encoder](../../../../src/fpas/std/compress/zstd/encode.fpas)

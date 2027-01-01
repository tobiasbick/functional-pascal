# Std.Text.Codecs

Use `Std.Text.Codecs` to convert between FPAS strings and external byte sequences.
Use [Std.Text.Utf8](utf8.md) to validate UTF-8 input directly.
For a complete value, call `Decode(Data, Config)` or `Encode(Text, Config)`.

## Choose a format

Set `Options.Format` to an `Encoding` value. The byte order stays fixed throughout the stream.

| Format | Representation |
| --- | --- |
| `Utf16Le`, `Utf16Be` | UTF-16 in little-endian or big-endian order |
| `Utf32Le`, `Utf32Be` | UTF-32 in little-endian or big-endian order |
| `Latin1` | ISO 8859-1 maps bytes 0 through 255 to the same scalar values |
| `Windows1252` | The [Windows-1252 mapping](https://www.unicode.org/Public/MAPPINGS/VENDORS/MICSFT/WINDOWS/CP1252.TXT) differs from Latin-1 at bytes `$80` through `$9F` |

Windows-1252 leaves `$81`, `$8D`, `$8F`, `$90` and `$9D` undefined.
The default `Fallback := Loss.Strict` reports `UndefinedByte` or `Unrepresentable`.
Select `Loss.Replace` to decode an undefined byte as U+FFFD or encode an unrepresentable scalar as `?`.
Both policies reject malformed Unicode.

## Byte order marks

Set `Options.Mark` for UTF-16 and UTF-32. The single-byte formats accept only `Bom.Preserve`.
A mark inside the stream is ordinary text.

| Policy | On input | On output |
| --- | --- | --- |
| `Bom.Preserve` (default) | Treat the first scalar as text | Add nothing |
| `Bom.Optional` | Consume a matching mark if present | Add nothing |
| `Bom.Required` | Require and consume a matching mark | Write one mark even for empty text |
| `Bom.Forbidden` | Reject a leading mark | Add nothing |

`Optional` and `Forbidden` reject a reversed mark. They also reject a first text scalar that would encode as a mark in either order.
To preserve a leading U+FEFF, select `Preserve` or `Required`.

## Convert blocks

1. Call `StartDecoder(Config)`. Keep the returned decoder for one stream.
2. Call `DecodeChunk(var State, Data)` for each block. It returns complete text and retains incomplete units and a pending high surrogate.
   Use `DecodeBytes` instead for a parser that consumes UTF-8 bytes.
3. At normal end of input, call `FinishDecoder(var State)`. It checks for incomplete sequences and a missing required mark.
   On interruption, keep the state to resume or discard it.

For encoding, call `StartEncoder(Config)` and pass each complete string to `EncodeChunk(var State, Text)`.
Append the bytes from `FinishEncoder(var State)` once.
After an error or a successful finish, further calls return `Closed`.

The first block in this example ends inside the low surrogate.

```pascal run
program ConvertText;

uses Std.Console as Console;
uses Std.Text.Codecs as Codecs;

begin
  const Config: Codecs.Options := Codecs.Options(
    Format := Codecs.Encoding.Utf16Le, Mark := Codecs.Bom.Required
  );
  var State: Codecs.Decoder := Codecs.StartDecoder(Config).Unwrap();
  const Head: string := Codecs.DecodeChunk(var State, [$FF, $FE, $3D, $D8, 0]).Unwrap();
  const Tail: string := Codecs.DecodeChunk(var State, [$DE]).Unwrap();
  discard Codecs.FinishDecoder(var State).Unwrap();
  Console.WriteLn(Head + Tail);
  Console.WriteLn(Codecs.Encode(Head + Tail, Config).Unwrap().Length());
end program;

```

```text stdout
😀
6
```

## Limits and positions

`MaxBytes` limits the total output across all blocks. The default is [`Bytes.MaxLength`](../bytes.md).
Decoding counts UTF-8 bytes. Encoding counts external bytes including any mark.
The codec checks each complete scalar before appending it. An excess returns `OutputLimit`.
A negative or excessive limit or an incompatible mark policy returns `InvalidOptions`.

Offsets start at zero. Decode errors count input bytes including the mark.
An error in a surrogate pair points to its first code unit, even in an earlier block.
`InvalidScalar` reports a malformed sequence. `Incomplete` reports a partial unit or a pending high surrogate at the end.
Encode errors count input Unicode scalars. `InvalidMark` points to position zero.

## Compressed input

Set `Text := Some(Config)` in [`Std.Compress.Streams.Options`](../compress/streams.md#limits) when decoding compressed text.
The stream converts decompressed blocks to UTF-8 before delivery to a file, a consumer or a [record reader](../compress/streams.md#records).
A `TextFailed` error preserves the byte offset in the decompressed input. CSV and JSON Lines parser offsets refer to the resulting UTF-8.
The stream finishes the text decoder only after the compression decoder succeeds.

## Host strings

The codec preserves U+0000. The host chooses where a string ends.
The Windows [environment](../process/environmentvariables.md) and [directory](../process/directories.md) readers stop at NUL and reject malformed UTF-16.
[Windows text input](../ui/window/windows.md) skips unpaired surrogates. It can stop at NUL or use an explicit length.

[Public codec](../../../../src/fpas/std/text/codecs.fpas) ·
[Shared code units](../../../../src/fpas/std/text/codecs/units.fpas) ·
[Codec tests](../../../../tests/fpas/std/text/codecs.fpas) ·
[File and HTTP tests](../../../../tests/native/io/textstreams.fpas)

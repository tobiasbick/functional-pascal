# Std.Compress.Streams

Use `Create(Kind, Mode, Config)` to adapt a compression codec to the [transfer contract](../io/streams/transfer.md).
Select `Direction.Encode` or `Direction.Decode`. Keep one `Stream` for the full transfer.
The caller owns the input and output handles.

| Format | Encoder | Decoder |
| --- | --- | --- |
| [`Deflate`](deflate.md) | Raw DEFLATE | One stream, no checksum |
| [`Gzip`](gzip.md) | One gzip member | Concatenated members with CRC and size checks |
| [`Zlib`](zlib.md) | One zlib stream | One stream with Adler-32 verification |
| [`Zstd`](zstd.md) | Independent frame with checksum | Concatenated frames, optional [dictionary](zstd.md#dictionaries), verification when a checksum is present |

## Transfer bytes

Pass `Copy(var State, Input, Output, Limit, Pull, Push)` the same deadline on each attempt.
The operation drains each output block before it reads more input.
A short write advances only by the confirmed count. After `WriteFailed`, retry a recoverable error with the same state and handles.
`Ok(false)` indicates that input would block. Wait for readiness before you resume.
Only a normal end of input triggers finalization. `Ok(true)` confirms completion.
A codec failure is terminal.

For a custom consumer, call `Fill(var State, Input, Limit, Pull)`.
On `Data(N)`, `Pending(State)` returns `N`. Repeated calls to `Fill` return that count until you call `Take(var State)`.
Process the returned bytes before the next fill. Handle `WouldBlock` as a pause.
All output remains provisional until `EndOfStream`. A trailer can invalidate earlier output.

### Publish a file

Use `Publish(Input, Destination, Kind, Mode, Config, Limit, Pull)` for an unused destination.
The operation writes a [temporary file](../io/fs/temp.md) in the destination directory.
After a successful transfer, it synchronizes and closes the file, checks the deadline and publishes the file.
On failure, including `WouldBlock`, it discards the temporary file. Restart with fresh input.
An existing destination stays intact.

## Limits

| `Options` field | Default | Scope |
| --- | ---: | --- |
| `BlockBytes` | 4,096 | Input block from 1 through 65,536 bytes |
| `MaxEncodedBytes` | 16 MiB | Compressed bytes including headers and trailers |
| `MaxDecodedBytes` | 16 MiB | Plaintext bytes across all members or frames |
| `MaxWorkingBytes` | 24 MiB | Transfer buffers and codec workspace |
| `Dictionary` | `None` | Prepared dictionary for Zstandard decoding only |
| `Text` | `None` | Optional [text decoder](../text/codecs.md#compressed-input) after decompression |

The input limit permits one probe byte to detect excess input at the boundary.
The stream rejects excess output before forwarding it.
A decoder returns at most 64 KiB per block for the DEFLATE family and 128 KiB for Zstandard.

The workspace budget reserves three input blocks and 512 KiB for a DEFLATE family codec.
For Zstandard, replace 512 KiB with 8 MiB for encoding or 2 MiB for decoding.
A prepared dictionary adds 256 KiB for tables and three times the history length for its source and growing buffers.
The Zstandard decoder uses half the remaining budget for the window, up to 8 MiB.
This leaves space to grow the history buffer. `WorkingLimit` indicates insufficient space.
Text conversion reserves another 1 MiB. `MaxDecodedBytes` counts bytes before conversion.
Use `Text.MaxBytes` in the selected options to bound the UTF-8 output.
These limits cover byte buffers and codec data. Runtime overhead, host buffers and downstream storage have separate costs.

## Records

Import `Std.Compress.Streams.Records`. Pass a decoding stream, a borrowed input, a parser, the deadline, a pull callback and a visitor.

- `CsvRows(var State, Input, var Parser, Limit, Pull, Visit)` passes each row from a [CSV reader](../encoding/csv.md) to `Visit`.
- `JsonLines(var State, Input, var Parser, Limit, Pull, Visit)` passes each document from a [JSON Lines reader](../text/json/lines.md) to `Visit`.

Set the parser limits separately. Both readers accept UTF-8 across block boundaries.
Set `Options.Text` for a different source encoding. The decoder carries incomplete units across decompressed blocks.
They finish the last record only after the stream ends successfully.
On `Ok(false)`, keep both states and wait for input. A visitor that returns `false` stops the operation with `Rejected`.
On any error, discard both states. Commit provisional records only on `Ok(true)`.

## Decode one byte at a time

```pascal run
program DecodeStream;

uses Std.Compress.Gzip as Gzip;
uses Std.Compress.Streams as Streams;
uses Std.Console as Console;
uses Std.Io.Streams.Memory as Memory;
uses Std.Io.Streams.Transfer as Transfer;
uses Std.Text.Utf8 as Utf8;

function NeverCancelled(): boolean;
begin
  return false;
end function;

begin
  const Data: array of uint8 := Gzip.Compress('rain'.ToUtf8Bytes()).Unwrap();
  const Input: Memory.Source := Memory.Open(Data, 0, Data.Length()).Unwrap();
  const Output: Memory.Sink := Memory.Create(4).Unwrap();
  const Limit: Transfer.Deadline := Transfer.Start(5000, NeverCancelled).Unwrap();
  var State: Streams.Stream := Streams.Create(
    Streams.Format.Gzip, Streams.Direction.Decode, Streams.Options(BlockBytes := 1)
  ).Unwrap();
  if Streams.Copy(var State, Input, Output, Limit, Memory.Pull, Memory.Push).Unwrap() then
    Console.WriteLn(Utf8.Decode(Memory.Snapshot(Output).Unwrap()).Unwrap());
  end if;
end program;

```

```text stdout
rain
```

[Stream source](../../../../src/fpas/std/compress/streams.fpas) ·
[Codec adapter](../../../../src/fpas/std/compress/streams/codecs.fpas) ·
[Record readers](../../../../src/fpas/std/compress/streams/records.fpas) ·
[Contract tests](../../../../tests/native/io/transforms.fpas)

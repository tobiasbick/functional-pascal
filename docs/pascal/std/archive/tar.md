# Std.Archive.Tar

`Std.Archive.Tar` reads, writes, and extracts POSIX USTAR archives with bounded PAX (`x`) extended headers.
The unit stays independent of compression codecs. Compose it externally with `Std.Compress.Gzip` or `Std.Compress.Zstd` to handle `.tar.gz` or `.tar.zst` streams.

## Subunits

- `Std.Archive.Tar.Format` defines shared constants, types, USTAR header parsing/building, and bounded PAX record decoding/encoding.
- `Std.Archive.Tar.Reader` provides the sequential byte-buffer and `File.Reader` state machine.
- `Std.Archive.Tar.Writer` builds USTAR archives and emits PAX `x` headers when needed.
- `Std.Archive.Tar` re-exports the public API and implements controlled directory extraction via `Std.Archive.Extract` and `Std.Archive.Paths`.

## Types and Options

- `EntryKind`: `RegularFile` or `Directory`.
- `EntryInfo`: `Name`, `Kind`, `Size`, `Mode`, `ModifiedUnix`, `Uid`, `Gid`, `UserName`, and `GroupName`.
- `Entry`: `Info` and `Data` returned by `ReadEntriesBytes`.
- `Limits`: bounds enforced while reading and extracting:
  - `MaxEntries` (default `10000`)
  - `MaxEntryBytes` (default `67108864`)
  - `MaxTotalBytes` (default `268435456`)
  - `MaxPaxBytes` (default `65536`)
  - `MaxPaxRecords` (default `128`)
  - `MaxNameBytes` (default `4096`)
  - `MaxPathDepth` (default `64`)
- `ReadOptions`: holds `Budget: Limits`.
- `ExtractOptions`: holds `Budget: Limits` and `Policy: Paths.PathPolicy` (default `PathPolicy.Portable`).
- `TarError`: `InvalidOption`, `InvalidHeader`, `InvalidChecksum`, `Truncated`, `InvalidPax`, `UnsupportedSparse`, `UnsupportedEntryType(TypeFlag)`, `InvalidUtf8`, `LimitExceeded`, `TrailingData`, `ExtractFailed(Cause)`, `Io(Cause)`, and `InvalidState`.

## Reading

Use `OpenBytes` for in-memory bytes or `OpenReader` with `Std.Io.Fs.File.Reader` for streaming from disk.
`ReadEntriesBytes(Data, Options)` reads all entries into memory within `Limits`.

- In-memory sequence: `NextEntry`, `ReadChunk`, `ReadEntryBytes`, `FinishReader`.
- File sequence: `NextEntryFile`, `ReadChunkFile`, `ReadEntryBytesFile`, `FinishReaderFile`.

The reader enforces these rules:

- Accepts USTAR (`ustar\0` + `00`) and V7 empty magic with a valid unsigned checksum.
- Rejects malformed octal fields, invalid UTF-8 strings, non-zero directory sizes, and non-zero payload padding.
- Accepts regular files (`'0'` and `'\0'`) and directories (`'5'`).
- Parses bounded per-entry PAX (`'x'`) headers with strict `"<len> <key>=<value>\n"` framing for `path` and `size` overrides.
- Rejects `GNU.sparse.*` keys and `'S'` headers with `UnsupportedSparse`.
- Rejects dangling `'x'` headers and consecutive double `'x'` headers with `InvalidPax`.
- Rejects links, devices, FIFOs, global PAX (`'g'`), and GNU long headers (`'L'`, `'K'`) with `UnsupportedEntryType(TypeFlag)`.
- Requires two consecutive 512-byte zero blocks at end-of-archive. Extra all-zero block-aligned record padding is allowed. Non-zero trailing data returns `TrailingData`. Partial headers and single zero blocks return `Truncated`.

## Writing

Use `StartWriter`, `AddDirectory`, `AddFile`, and `FinishWriter`.

- Preserves entry names as passed and rejects empty names, NUL bytes, modes above `0o7777777`, and calls after `FinishWriter` (`InvalidState`).
- Uses USTAR `prefix` (up to 155 bytes) and `name` (up to 100 bytes) for ASCII paths that split cleanly on `/`.
- Emits a preceding PAX `x` header with `path` for non-ASCII UTF-8 paths or paths that cannot split into USTAR fields, and `size` when size exceeds the 8 GiB - 1 octal limit.
- Appends zero padding after file payloads and two 512-byte zero end-of-archive blocks on `FinishWriter`.

## Composing With Compression

Keep archive framing separate from compression. Decompress outside `Std.Archive.Tar` before reading or extracting:

```pascal
program ComposeTarGzip;

uses Std.Archive.Tar as Tar;
uses Std.Compress.Gzip as Gzip;
uses Std.Console as Console;

begin
  var Writer: Tar.Writer := Tar.StartWriter();
  discard Tar.AddFile(var Writer, 'hello.txt', 'Hello, tar!'.ToUtf8Bytes(), 420).Unwrap();
  const TarBytes: array of uint8 := Tar.FinishWriter(var Writer).Unwrap();
  const GzBytes: array of uint8 := Gzip.Compress(TarBytes).Unwrap();
  const Uncompressed: array of uint8 := Gzip.Decompress(GzBytes, 65536).Unwrap();
  const Options: Tar.ReadOptions := Tar.ReadOptions();
  const Entries: array of Tar.Entry := Tar.ReadEntriesBytes(Uncompressed, Options).Unwrap();
  Console.WriteLn(Entries.Length());
end;

end program;

```

## Controlled Extraction

`ExtractBytesToDirectory(Data, Destination, Options)` and `ExtractFileToDirectory(Path, Destination, Options)` stage entries in a private sibling directory through `Std.Archive.Extract`.
PAX `path` and `size` overrides are applied before path validation.
On any parse, validation, limit, trailing-data, or I/O failure, extraction rolls back the staging directory and leaves `Destination` absent.
If rollback succeeds, the caller receives the original error.
If rollback fails, the caller receives `TarError.ExtractFailed(ExtractError.IncompleteCleanup(Path, Cause))`.

## Sources

- [Std.Archive.Tar](../../../../src/fpas/std/archive/tar.fpas)
- [Std.Archive.Tar.Format](../../../../src/fpas/std/archive/tar/format.fpas)
- [Std.Archive.Tar.Reader](../../../../src/fpas/std/archive/tar/reader.fpas)
- [Std.Archive.Tar.Writer](../../../../src/fpas/std/archive/tar/writer.fpas)

## Tests

- [Tests.Fpas.Std.Archive.Tar](../../../../tests/fpas/std/archive/tar.fpas)

# `Std.Archive.Zip`

`Std.Archive.Zip` reads, writes, and extracts single-volume ZIP32 archives.
Import it as `uses Std.Archive.Zip as Zip;`.

## Scope

The unit supports single-volume ZIP32 archives with these compression methods:

- `Method.Stored` (method `0`).
- `Method.Deflated` (method `8`, raw RFC 1951 via `Std.Compress.Deflate`).

The reader validates end-of-central-directory records, central directory headers, local file headers, and trailing data descriptors (12-byte bare and 16-byte signed).
It rejects multi-disk archives, ZIP64 markers and extra fields, encrypted or masked headers, unsupported compression methods, invalid UTF-8 names, metadata mismatches, and overlapping entry spans.

Unix symlink entries (`S_IFLNK` with a Unix or macOS creator) are flagged with `EntryInfo.IsSymlink`.
`ReadEntryBytes`, `ReadEntryFile`, and extraction reject symlink and other non-regular, non-directory Unix entries with `ZipError.UnsupportedEntry`.

## Types

| Type | Purpose |
| --- | --- |
| `Method` | Compression method (`Stored` or `Deflated`) |
| `EntryInfo` | Verified entry metadata, byte offsets, flags, and symlink indicator |
| `Limits` | Entry, central directory, comment, name, size, working-memory, and depth bounds |
| `ReadOptions` | `Budget: Limits` and `RejectOverlaps: boolean` |
| `ExtractOptions` | `Budget: Limits` and `Policy: Paths.PathPolicy` |
| `Archive` | Parsed `Entries: array of EntryInfo` in central directory order |
| `WriteEntry` | Entry description for `BuildArchive` |
| `Writer` | Stateful ZIP32 writer finalized once by `Finish` |
| `ZipError` | Error variants returned by inspection, reading, writing, and extraction |

Default `Limits` values are `MaxEntries = 10000`, `MaxCentralDirBytes = 16777216`, `MaxCommentBytes = 65535`, `MaxNameBytes = 4096`, `MaxEntryBytes = 67108864`, `MaxTotalBytes = 268435456`, `MaxWorkingBytes = 262144`, and `MaxPathDepth = 64`.

## Inspect and read

Listing and reading stay independent of filesystem extraction.

- `InspectBytes(Data, Options)` parses and validates an in-memory archive.
- `InspectFile(Channel, FileSize, Options)` parses an archive through bounded positional `FileChannel.ReadAt` transfers (at most 65536 bytes per read).
- `ReadEntryBytes(Data, Info, Options)` decodes and verifies one entry from memory.
- `ReadEntryFile(Channel, FileSize, Info, Options)` streams, decodes, and verifies one entry from `Channel`.

Both read routines verify exact uncompressed size and IEEE CRC-32 checksum via `Std.Compress.Crc32`.
They reject truncated payloads and trailing bytes inside compressed streams.

## Write

Use `StartWriter`, `AddDirectory`, `AddFile`, and `Finish` to build a single-volume ZIP32 archive.

```pascal fragment=declarations
uses Std.Archive.Zip as Zip;

function MakeArchive(): result of [array of uint8, Zip.ZipError];
begin
  var W: Zip.Writer := Zip.StartWriter();
  discard try Zip.AddDirectory(var W, 'docs');
  discard try Zip.AddFile(var W, 'docs/hello.txt', 'hello'.ToUtf8Bytes(), Zip.Method.Deflated);
  return Zip.Finish(var W);
end function;
```

- Entry names must be non-empty, slash-separated, relative (no leading `/`), and free of NUL or `\`.
- `AddDirectory` appends a trailing `/` when absent.
- Non-ASCII UTF-8 names set general purpose bit `11` (`Utf8Flag`).
- `AddFile` writes known CRC-32 and sizes directly in the local header without data descriptors.
- Calling `AddDirectory`, `AddFile`, or `Finish` after `Finish` returns `ZipError.InvalidState`.
- Archives above `$FFFF` entries or `$FFFFFFFF` bytes return `ZipError.UnsupportedZip64`.
- `BuildArchive(Entries)` writes an array of `WriteEntry` values in one call.

## Controlled extraction

`ExtractBytesToDirectory` and `ExtractFileToDirectory` reuse [controlled archive extraction](extract.md).

1. Inspect the archive with overlap rejection enabled.
2. Pre-validate every entry name, collision key, file-versus-directory conflict, entry kind, and size limit before creating the staging directory.
3. Stage directories and streamed file payloads inside a sibling temporary directory using `Std.Archive.Extract`.
4. Verify exact uncompressed length and CRC-32 for every entry.
5. Roll back the staging directory on any failure and leave `Destination` absent.
6. Publish `Destination` with `Extract.Commit` only after every entry succeeds.

If rollback succeeds, the caller receives the original error.
If rollback fails, the caller receives `ZipError.ExtractFailed(ExtractError.IncompleteCleanup(Path, Cause))`.

## Sources and tests

- [Std.Archive.Zip](../../../../src/fpas/std/archive/zip.fpas)
- [Std.Archive.Zip.Format](../../../../src/fpas/std/archive/zip/format.fpas)
- [Std.Archive.Zip.Reader](../../../../src/fpas/std/archive/zip/reader.fpas)
- [Std.Archive.Zip.Writer](../../../../src/fpas/std/archive/zip/writer.fpas)
- [Tests.Fpas.Std.Archive.Zip](../../../../tests/fpas/std/archive/zip.fpas)

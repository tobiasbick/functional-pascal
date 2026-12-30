# Controlled Archive Extraction

`Std.Archive.Paths` and `Std.Archive.Extract` are internal standard library units.
Archive readers use them to validate entry names and extract files into a private staging directory.

## Path Validation Rules

`Std.Archive.Paths.Validate` checks each relative entry path under a `PathPolicy` and `PathLimits`.
`PathPolicy.Portable` is the default policy. It enforces the union of POSIX and Windows safety rules.

`Validate` rejects these inputs:

- Empty paths and paths that become empty after removing a trailing slash on a directory.
- NUL bytes, C0 control bytes (below byte value 32), and DEL (127).
- Leading forward slashes (`AbsolutePath`).
- Backslashes anywhere in the path (`BackslashSeparator`).
- Drive prefixes and colons anywhere in the path (`DriveOrStream`).
- Empty segments (`a//b`), `.` segments, `..` segments, and trailing slashes on regular files (`InvalidSegment`).
- Paths longer than `MaxPathBytes`, segments longer than `MaxSegmentBytes`, and depths above `MaxPathDepth`.

Under `Portable` and `Windows`, `Validate` also rejects:

- Segments that end with `.` or space (`TrailingDotOrSpace`).
- Windows reserved device names (`CON`, `PRN`, `AUX`, `NUL`, `COM1` through `COM9`, and `LPT1` through `LPT9`).
  This check ignores ASCII case and inspects the name before the first `.` (for example `nul.txt`).

A directory entry can include one trailing `/`. `Validate` removes that trailing slash from `Canonical`.

## Collision Handling

`Std.Archive.Paths.Registry` tracks every accepted entry and its implicit parent directories.
Under `Portable` and `Windows`, collision keys use ASCII lowercase so `README.md` and `readme.md` collide.

- Duplicate files return `PathError.Collision`.
- Duplicate explicit directories return `PathError.Collision`.
- Implicit parent directories created by earlier descendants accept a later explicit directory entry.
- Any file-versus-directory mismatch at the same path or along an ancestor prefix returns `PathError.FileDirectoryConflict`.

Failed `Register` calls leave the `Registry` unchanged.
Use `ContainsKey(Reg, Key)` to check whether a key is already recorded.

## Staging and Limits

`Std.Archive.Extract.CreateStage` validates that the destination does not exist and its parent is a real directory.
It uses `DefaultPolicy()` (`PathPolicy.Portable`). Use `CreateStageWithPolicy` to select another policy.
It creates a sibling temporary directory via `Std.Io.Fs.Temp.CreateDirectory`, verifies containment with `File.OpenRoot`,
and calls `Temp.Keep` so the `Session` owns explicit cleanup.
Use `DestinationPath(S)` and `StageDirectory(S)` to read the paths owned by a `Session`.

`Session` holds only copyable state. Each filesystem call opens `File.Root` locally with `using const`
and uses directory-relative operations (`CreateAt`, `OpenWriteAt`, `MoveAt`, `DeleteAt`, and `StatAt`).

`ExtractLimits` bounds:

- `MaxEntries`: maximum files and explicit directories (default `10000`).
- `MaxEntryBytes`: maximum expanded bytes per file (default `67108864`).
- `MaxTotalBytes`: maximum expanded bytes across all files (default `268435456`).
- `Paths`: `PathLimits` defaults (`4096` bytes, depth `64`, segment `255` bytes).

## Writing, Publication, and Cleanup

- `EnsureDirectory` creates each missing directory segment with `Directory.CreateAt`.
  If a directory already exists at the segment, `Fs.StatAt` verifies that it is not a link or file.
- `WriteFileBytes` writes the complete payload to a unique `.fpas-extract-part-N` file with `WriteMode.CreateNew`,
  synchronizes it with `File.Sync`, and moves it into place with `File.MoveAt`.
- `BeginFile`, `WriteFileChunk`, `CommitFile`, and `AbortFile` provide the same staging flow for streaming writers.
- `Commit` re-checks that the destination does not exist and moves the staging directory to `Destination` with `Directory.Move`.
- `Rollback` deletes only the active part file, recorded files, and recorded directories in reverse order,
  then removes the empty staging directory. It returns `IncompleteCleanup` if any removal fails and leaves `Destination` absent.
  ZIP and TAR report this failure through `ExtractFailed`. The path identifies the first failed removal.
  A file created by another owner can keep the staging directory nonempty.

## Sources

- [Std.Archive.Paths](../../../../src/fpas/std/archive/paths.fpas)
- [Std.Archive.Extract](../../../../src/fpas/std/archive/extract.fpas)
- [Native extraction tests](../../../../tests/native/io/archiveextract.fpas)
- [Rollback with an unrelated file in the staging directory](../../../../tests/native/io/archivecleanup.fpas)

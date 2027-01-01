# `Std.Io.Fs`

Use `uses Std.Io.Fs as Fs;` for metadata and the common error type of the
[standard library](../README.md).
Use [File](fs/file.md), [Directory](fs/directory.md), [Link](fs/link.md),
[Path](fs/path.md), [Resolve](fs/resolve.md), [Temp](fs/temp.md), and
[Watch](fs/watch.md) for their respective operations.

- `Fs.Stat(Path)` returns `result of [Fs.EntryInfo, Fs.IoError]`.
  `Kind` is `RegularFile`, `Directory`, `Symlink`, or `Other`.
  `Size` is the byte length of a regular file and zero for other entries.
  The final entry is inspected directly, including symlinks.
- `Fs.StatTarget(Path)` follows symbolic links and returns the target's
  `EntryInfo`. A dangling link returns `NotFound`.
- `Fs.Exists(Path)` returns `result of [boolean, Fs.IoError]`.
  A missing entry is `Ok(false)`. Other errors propagate.
- `Fs.ReadBytes` and `Fs.WriteBytes` also provide the corresponding
  [file operations](fs/file.md).

## Entry metadata

Use [`StatAt`](fs/file.md#open-relative-to-a-directory) to read metadata
relative to an open directory handle.
`EntryInfo.Attributes` has type `EntryAttributes`.
`EntryInfo.Identity` has type `option of [FileIdentity]`.

| Field | Value |
| --- | --- |
| `Attributes.ReadOnly` | The Windows read-only flag or the absence of POSIX write permission bits |
| `Attributes.Hidden` | The Windows hidden flag or a leading dot in the queried POSIX leaf name |
| `Attributes.Executable` | Whether POSIX reports an execute bit for the entry, or `None` when unavailable |
| `Attributes.DirectoryLink` | Whether Windows reports a symbolic link with the directory attribute |
| `Identity` | An optional opaque value with `Volume`, `Low`, and `High` fields |
| `LinkCount` | The number of hard links, or zero when unavailable |
| `ModifiedAt`, `AccessedAt`, `ChangedAt`, `CreatedAt` | Optional data modification, access, metadata change, and creation times |

Compare available identities to find out whether two paths refer to the same
live filesystem entry. Hard links share an identity. Identifiers can be reused
after deletion. Attribute flags describe metadata. Access checks also depend
on the caller and filesystem permissions.

A `FileTime` has signed `Seconds` since the Unix epoch and `Nanoseconds`
from zero through 999999999. The host rounds seconds down for times before
the epoch. Timestamp precision and availability depend on the filesystem.
The POSIX adapter reports creation time when the platform exposes it through
`stat`.

`SetTime(Path, Field, Value, FollowLink)` sets the access or modification time
of a regular file or directory. `SetAttribute(Path, Field, Enabled, FollowLink)`
changes `ReadOnly` on both platforms, `Hidden` on Windows, and `Executable`
on POSIX. An unsupported attribute returns `WrongType`. Set `FollowLink` to
false to reject a final symbolic link. Windows rounds timestamps down to a
100-nanosecond boundary.

## Errors and effects

Use `Describe(Operation, Path, Cause)` to build an `IoDiagnostic` for an
operation that returned `Error(Cause)`. `NativeCode` holds the numeric OS
error code when the host supplied one. The field is `None` for errors that
originate in FPAS or that the host detects without an OS error code.
Use `ErrorName(Cause)` to print the variant name.

`IoError` variants are `NotFound`, `AccessDenied`, `Limit`, `Timeout`, `Other`,
`AlreadyExists`, `NotEmpty`, `WrongType`, `CrossDevice`, `InvalidPath`,
`InvalidText`, `Busy`, and `DiskFull`. The same family carries
`TerminalInputRequired`, `TerminalOutputRequired`, and
`TerminalInputAndOutputRequired` for [terminal sessions](../console.md#interactive-terminal).

`Busy` indicates lock contention, a sharing conflict, or a destination that
changed during replacement. `DiskFull` indicates that storage space or disk
quota is exhausted. `Limit` indicates other host limits, such as file size or
available handles.

Relative paths resolve from the process working directory. The native runtime
runs filesystem operations in background workers and resumes the FPAS call
when its result is ready. A [parallel initializer](../../language/concurrency/parallel.md#io-and-shared-state)
can use supported read-only operations such as `Fs.ReadBytes` and `Fs.Stat`.
It cannot mutate the filesystem or use operations on open file handles.
Filesystem mutations in separate [tasks](../execution/tasks.md)
can run in either order. Filesystem access is forbidden in contracts.

Source [Std.Io.Fs](../../../../src/fpas/std/io/fs.fpas).

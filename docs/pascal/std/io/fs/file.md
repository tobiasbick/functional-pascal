# `Std.Io.Fs.File`

Import as `uses Std.Io.Fs.File as File;`. Operations return a `result` with
[`Fs.IoError`](../fs.md).

Use `File.Pull` and `File.Push` as [byte transfer callbacks](../streams/transfer.md#choose-callbacks)
for files and standard handles. File operations can finish after the transfer deadline.
Flush a [buffered writer](../streams/writers.md) before calling `Sync` on a regular file.

| Function | Behavior |
| --- | --- |
| `OpenRead(Path)` | Open a regular file for reads and return a `Reader` |
| `ReadChunk(Input, MaxBytes)` | Read and advance by up to `MaxBytes` bytes from a reader |
| `ReadExactly(Input, Count)` | Read exactly `Count` bytes from the current position, across multiple chunks if needed |
| `Size(Input)` | Return the current size in bytes of the open file |
| `ReadBytes(Path)` | Read the entire regular file into `array of uint8` |
| `ReadText(Path)` | Read UTF-8 into a `string`, returning `InvalidText` on invalid encoding |
| `WriteBytes(Path, Data)`, `WriteText(Path, Text)` | Write a new file or replace its contents |
| `ReplaceBytes(Path, Data)` | Atomically replace an existing writable regular file and preserve its permissions |
| `Create(Path)`, `CreateBytes(Path, Data)` | Create a new empty or populated file and return `AlreadyExists` on collision |
| `PublishBytes(Path, Data)` | Create or atomically replace a regular file and return the byte count |
| `PublishBytesDurable(Path, Data)` | Synchronize and publish a new file or a complete replacement |
| `CreateBytesDurable(Path, Data)` | Synchronize and publish a new file at an unused path |
| `ReplaceBytesDurable(Path, Data)` | Synchronize and atomically replace a writable regular file, preserving its permissions |
| `TryLock(Path)` | Acquire a scoped exclusive `Lock` on a dedicated file, or return `Busy` |
| `AppendBytes(Path, Data)`, `AppendText(Path, Text)` | Add data at the end, creating the file if needed |
| `Copy(Source, Destination)`, `CopyReplacing(Source, Destination)` | Copy regular-file data in blocks. Use `CopyReplacing` to replace the destination |
| `Move(Source, Destination)`, `MoveReplacing(Source, Destination)` | Rename a file within a filesystem. Use `MoveReplacing` to replace the destination |
| `Delete(Path)` | Remove a file or a symlink entry |

`ReadExactly` accepts a byte count from zero through [`Std.Bytes.MaxLength`](../../bytes.md).
It returns `Limit` for other counts and `Other` if the input ends early.
A short read advances the position by the number of bytes received.

The write, replace, create and append functions return the byte count as `uint64`.
Successful copies, moves and deletes return `Ok(true)`. Copy and move
without replacement return `AlreadyExists` on collision. Moves across
filesystems return `CrossDevice`.

`ReplaceBytes` stages the new contents beside the destination and publishes
them in one rename. On Linux, it preserves the owner, group, read, write and
execute bits, and access ACLs. On Windows, it preserves the discretionary ACL.
A missing destination returns `NotFound`. A symbolic link is rejected.

Use `PublishBytes` when either creation or replacement is acceptable.
The parent directory must exist. If another writer creates the file before publication, the routine retries once as a replacement.
The same rule applies to `PublishBytesDurable`. A directory or symbolic link cannot serve as the destination.

On POSIX filesystems without exclusive rename support, `Move` creates a
destination link before unlinking the source. If unlinking fails, both
names remain available.

Text operations preserve text exactly, including line endings. A UTF-8 BOM
in the input becomes the initial Unicode character.

## Durable writes

Use `CreateBytesDurable` for a new file and `ReplaceBytesDurable` for an
existing file. Both synchronize the complete staged file before publishing it.
An error during staging leaves the destination untouched.
The functions return the byte count after successful publication and synchronization.

POSIX synchronizes the parent directory after publication. If that step fails,
the function returns an error and the new contents can already be visible.
Windows flushes the staged file and requests write-through for publication.
NTFS uses the request to synchronize rename metadata. Durability also depends
on the filesystem and storage device.

Use [Temp.PublishReplacingDurable](temp.md) to replace a large file written
in blocks.

For independent paths, [bounded batches](../../execution/tasks.md#bounded-batches) limit how many file operations are active at once.

## Coordinate writers

Use `TryLock` on a dedicated lock file that every writer agrees to use.
Bind the returned `Lock` with `using const`. The runtime releases the lock at scope
exit, including on failure. The lock file stays in place. Keep this path stable
and use a separate path for data. A directory or a symbolic link in the final
segment returns `WrongType`.

When a lock is held, another attempt returns `Busy` without waiting for release.
Hold the lock across the entire read, modify and write sequence. Writers that
use the same lock coordinate even when they atomically replace the data file.

This routine replaces an existing `state.bin` while holding `state.lock`.

```pascal fragment=declarations
uses Std.Io.Fs as Fs;
uses Std.Io.Fs.File as File;

function UpdateState(Data: array of uint8): result of (uint64, Fs.IoError);
begin
  using const Held: File.Lock := try File.TryLock('state.lock');
  return File.ReplaceBytesDurable('state.bin', Data);
end function;
```

## Use an open file

| Function | Behavior |
| --- | --- |
| `OpenReadWithLinks(Path, Links)` | Open an existing regular file with an explicit final link policy |
| `OpenWrite(Path, Mode, Links)` | Open a regular file for writes and return a `Writer` |
| `Position(Handle)` | Query the current byte offset |
| `Seek(Handle, Offset)` | Set the absolute byte offset and return it |
| `SetLength(Handle, Length)` | Resize a writable file and return the new size |
| `WriteChunk(Handle, Data)` | Write up to 65536 bytes and return the count |
| `WriteAll(Handle, Data)` | Write the entire array in blocks and return the count |
| `Sync(Handle)` | Flush file data and metadata and return `Ok(true)` |
| `AppendBytesDurable(Path, Data)` | Append bytes, synchronize the open file and return the count |
| `LockWithin(Path, TimeoutMs)` | Wait up to the given time for the lock |

Select `LinkPolicy.Reject` or `LinkPolicy.Follow` for the final component.
`WriteMode.Update` opens an existing file. `CreateNew` requires a free name.
`Truncate` creates a new file or clears the existing file. `Append` creates the
file if necessary and sends each write to EOF. `Update`, `CreateNew` and
`Truncate` also allow `ReadChunk` on the same handle. Append handles reject
reads and size changes. An offset past the signed 64-bit range returns `Limit`.

Bind active handles with `using const`. `WriteAll` and `AppendBytesDurable`
can leave a written prefix if a later write fails. A synchronization failure
can follow a visible append. An append split into several writes can interleave
with another writer. Use a dedicated lock to coordinate full records.
`LockWithin` returns `Timeout` if the wait expires and behaves like `TryLock`
when the timeout is zero.

Use [`Std.Io.Streams`](../streams.md) to read UTF-8 lines from an open file.

## Positional access

Use `File.Share(Handle)` to borrow a regular file for [scoped tasks](../../execution/tasks.md).
Pass the copyable `FileChannel` to each task. Keep its token opaque.
Join the tasks before the owner's `using const` scope ends.
Closing the owner waits for active transfers. A stale channel returns `WrongType`.

| Call | Behavior |
| --- | --- |
| `Channel.ReadAt(Offset, MaxBytes)` | Request 1 through 65536 bytes. A short read is valid. An empty array indicates EOF. |
| `Channel.WriteAt(Offset, Data)` | Write up to the first 65536 bytes. Advance the next offset by the returned count. |

Offsets count bytes from zero. Neither call changes the sequential position.
The offset plus the requested transfer size must fit in a signed 64-bit integer.
An invalid range or read count returns `Limit`. An empty write returns zero.
An append handle rejects `Share`. A read-only channel rejects writes. Both return `AccessDenied`.

Run independent reads and disjoint writes concurrently. Order overlapping writes
and reads that depend on them yourself. The runtime guarantees no ordering for overlapping ranges.
On the same handle, sequential operations, `Sync` and `SetLength` wait for active positional transfers.
A separate open has independent synchronization. Cancellation cannot undo a write already submitted to the OS.

This example replaces the second byte and reads from the original cursor.

```pascal
program PatchBytes;

uses Std.Io.Fs.File as File;
uses Std.Io.Fs.Temp as Temp;
uses Std.Test.Assert as Assert;

begin
  using const Entry: Temp.Entry := Temp.CreateDirectory('', 'byte-offsets-').Unwrap();
  using const Output: File.Writer := File.OpenWrite(
    Temp.Path(Entry).Unwrap() + '/data', File.WriteMode.CreateNew, File.LinkPolicy.Reject
  ).Unwrap();
  discard File.WriteAll(Output, [10, 11]).Unwrap();
  discard File.Seek(Output, 0).Unwrap();
  const Channel: File.FileChannel := File.Share(Output).Unwrap();
  Assert.Equal(cast 1 as uint64, Channel.WriteAt(1, [42]).Unwrap());
  Assert.Equal([cast 42 as uint8], Channel.ReadAt(1, 1).Unwrap());
  Assert.Equal([cast 10 as uint8], File.ReadChunk(Output, 1).Unwrap());
end;

end program;

```

`OpenReadAt` and `OpenWriteAt` resolve a path relative to a directory.
`ReadAt` and `WriteAt` select bytes in an already open file.

See the [positional tests](../../../../../tests/native/io/positional.fpas)
and [pending transfer fixture](../../../../../tests/native/io/positional_client.fpas).

## Open relative to a directory

Bind `File.OpenRoot(Path).Unwrap()` with `using const` to hold a base directory.
The host rejects a symbolic link in the final component of the base path.

| Routine | Behavior |
| --- | --- |
| `File.OpenReadAt(Base, Relative)` | Open an existing regular file below the base |
| `File.OpenWriteAt(Base, Relative, Mode)` | Open a regular file with the specified write mode |
| [`Fs.StatAt(Base, Relative)`](../fs.md#entry-metadata) | Read metadata for the final entry, including a symbolic link |
| [`Directory.ListAt(Base, Relative)`](directory.md#enumerate-entries) | List immediate names. An empty path selects the base |
| `Directory.CreateAt(Base, Relative)`, `Directory.DeleteAt(Base, Relative)` | Create a directory or remove an empty directory |
| `File.DeleteAt(Base, Relative)` | Remove a file or symbolic link |
| `File.MoveAt(Base, Source, Destination)` | Move an entry to an unused name below the same base |

Use slash-separated relative paths. Empty components, `.`, `..`, colons, and
backslashes return `InvalidPath`. The host rejects symbolic links in intermediate
components. File opens and directory listings also reject a final symbolic link.
`DeleteAt` and `MoveAt` act on the final entry itself.

`MoveAt` requires exclusive rename support. Use a base tree where you
control permission to rename directory entries.

## Read a file in blocks

Bind the `Reader` with `using const`. The runtime closes the file when the binding
leaves scope, including on early return and failure.
`OpenRead` returns `WrongType` for a directory or a symbolic link in the final
path segment.

`ReadChunk` accepts 1 through 65536 bytes. Other counts return `Limit` and
leave the position unchanged. Each new reader starts at byte offset zero.
An empty successful result means EOF. A read can return a shorter block. The runtime reserves space for the requested
count before reading. If the reservation fails, `Limit` leaves the position unchanged. `Size` leaves the read position unchanged.
Reads and size queries use the open file even if its path changes.
An I/O failure after a partial read can advance the position.

Run the example in a directory that contains a regular file named `input.bin`.

```pascal
program ReadPrefix;

uses Std.Console as Console;
uses Std.Io.Fs.File as File;

begin
  using const Input: File.Reader := File.OpenRead('input.bin').Unwrap();
  const Prefix: array of uint8 := File.ReadChunk(Input, 32).Unwrap();
  if Prefix.Length() = 0 then
    Console.WriteLn('Empty file');
  end if;
end;

end program;

```

Source [Std.Io.Fs.File](../../../../../src/fpas/std/io/fs/file.fpas).
Tests [Filesystem operations](../../../../../tests/fpas/std/io/fs/filesystem.fpas)
and [durable writes and locking](../../../../../tests/fpas/std/io/fs/write.fpas).
The [extended I/O test](../../../../../tests/fpas/std/io/fs/complete.fpas)
checks file positions, writes, synchronization and lock timeouts.

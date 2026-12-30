# `Std.Io.Fs.Mapping`

Import as `uses Std.Io.Fs.Mapping as Mapping;`.
This unit maps byte ranges of regular files into scoped owners without exposing raw pointers.

## Operations

| Routine or method | Behavior |
| --- | --- |
| `OpenRead(Path)` | Open the full regular file for read-only mapping |
| `OpenReadRange(Path, Offset, Length)` | Open `[Offset, Offset + Length)` for read-only mapping |
| `OpenWrite(Path)` | Open the full regular file for exclusive writable mapping |
| `OpenWriteRange(Path, Offset, Length)` | Open `[Offset, Offset + Length)` for exclusive writable mapping |
| `Length(Self)`, `Offset(Self)` | Return the logical byte count and starting file offset |
| `HasView(Self)` | Return `false` for empty ranges that create no native view |
| `ReadBytes(Self, Start, Count)`, `ReadAll(Self)` | Copy checked logical bytes into a new `array of uint8` |
| `ReadByte(Self, Index)` | Read one checked logical byte |
| `ReadU16Le`, `ReadU32Le`, `ReadU64Le` | Read checked little-endian unsigned integers |
| `ReadI32Le`, `ReadI64Le` | Read checked little-endian two's complement signed integers |
| `WriteBytes(Self, Start, Data)`, `WriteByte(Self, Index, Value)` | Write checked bytes inside a `WriteMapping` |
| `WriteU32Le`, `WriteU64Le` | Write checked little-endian unsigned integers |
| `Flush(Self)` | Synchronize modified bytes and the backing file; return `FlushFailed(Code)` on failure |

Bind each `ReadMapping` and `WriteMapping` with `using const`.
All internal addresses and handles stay private.
`ReadBytes` checks the logical range before calling [the bulk byte copy](../../interop-c.md#copy-a-byte-range).
The result remains valid after writes to the mapping and after the view closes.

## Empty ranges and granularity

The host aligns each native view down to the platform allocation granularity.
`Adjust` hides leading alignment bytes, so callers observe only the requested logical range.
When `Length` is `0`, `OpenReadRange` and `OpenWriteRange` validate the path and offset without creating a native view.
`HasView()` returns `false` on an empty range, `ReadAll()` returns `[]`, and element reads return `MappingError.InvalidRange`.
If `Offset`, `Length`, or `Offset + Length` exceeds the file size or signed 64-bit bounds, the open fails.

## Platform behavior

| Aspect | Windows | Linux |
| --- | --- | --- |
| Read-only open | `GENERIC_READ` with `FILE_SHARE_READ` only (omits write and delete sharing) | `O_RDONLY`, `O_NOFOLLOW`, `O_CLOEXEC` |
| Truncation protection | Live `ReadMapping` blocks concurrent writers and truncation | Cannot stop external truncation (`SIGBUS`); use only controlled immutable files |
| Writable open | `GENERIC_READ or GENERIC_WRITE` with `dwShareMode = 0` (exclusive) | `O_RDWR`, `O_NOFOLLOW`, `O_CLOEXEC`, plus non-blocking `flock(LOCK_EX | LOCK_NB)` |
| Contention error | `ERROR_SHARING_VIOLATION` / `ERROR_LOCK_VIOLATION` maps to `Busy` | `EAGAIN` / `EWOULDBLOCK` maps to `Busy` |
| Symlinks and directories | Rejects non-disk handles, directories, and reparse points (`NotRegularFile`) | Rejects symlinks (`ELOOP`) and non-regular files via `fstat` (`NotRegularFile`) |
| Explicit flush | `FlushViewOfFile` on the logical range, then `FlushFileBuffers` | `msync` with `MS_SYNC` on the aligned view, then `fsync` |
| Release order | `UnmapViewOfFile`, then `CloseHandle(mapping)`, then `CloseHandle(file)` | `munmap`, then `close(fd)` |

`release procedure Close` runs on scope exit and on any partial acquisition failure.
`Close` does not flush a `WriteMapping`; call `Flush` explicitly before leaving scope to observe durability errors.

## Example

```pascal
program MapFile;

uses Std.Io.Fs.File as File;
uses Std.Io.Fs.Mapping as Mapping;
uses Std.Io.Fs.Temp as Temp;
uses Std.Test.Assert as Assert;

begin
  using const Entry: Temp.Entry := Temp.CreateDirectory('', 'mapping-demo-').Unwrap();
  const Path: string := Temp.Path(Entry).Unwrap() + '/sample.bin';
  discard File.WriteBytes(Path, [1, 2, 3, 4]).Unwrap();

  using const View: Mapping.ReadMapping := Mapping.OpenReadRange(Path, 1, 2).Unwrap();
  Assert.Equal([cast 2 as uint8, 3], View.ReadAll().Unwrap());
end;

end program;

```

## Sources and tests

- Public unit: [mapping.fpas](../../../../../src/fpas/std/io/fs/mapping.fpas)
- Host implementation: [mapping/host.fpas](../../../../../src/fpas/std/io/fs/mapping/host.fpas)
- Native tests: [mapping.fpas](../../../../../tests/native/io/mapping.fpas)

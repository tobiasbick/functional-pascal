# `Std.Io.Fs.Temp`

Import as `uses Std.Io.Fs.Temp as Temp;`. Bind the returned `Entry` with
`using const` to remove it at scope exit, including on early return.
Directory cleanup removes the full tree.

| Routine | Result on success |
| --- | --- |
| `CreateFile(Parent, Prefix)` | An owned entry for a new empty file |
| `CreateDirectory(Parent, Prefix)` | An owned entry for a new empty directory |
| `Path(Temporary)` | The known absolute path of the entry as a `string` |
| `Keep(Temporary)` | The source path after disabling scope cleanup |
| `Publish(Temporary, Destination)` | The absolute destination path after an exclusive move |
| `PublishReplacingDurable(Temporary, Destination)` | The destination path after a synchronized replacement |

All routines return a `result` with [`Fs.IoError`](../fs.md).
Creation reserves a new name without replacing an existing entry.
The parent directory must already exist. Pass the destination's parent
to create a temporary file beside it.

An empty parent selects the system temporary directory. On POSIX the runtime
uses `TMPDIR` when set and nonempty, or `/tmp` otherwise.
An empty prefix selects `.fpas-`. A prefix can contain up to 64 ASCII
letters, digits, periods, underscores, or hyphens.
A prefix with other characters returns `InvalidPath`.

On Windows, entries inherit access permissions from the parent directory.
On POSIX, entries grant access to the owner only.
Use a parent directory where you control who can rename or replace entries.
Creation retains an open handle to the entry. POSIX opens new directories
immediately after creating them in the controlled parent. Cleanup removes the entry only if its identity still matches the reserved
entry. An absent name or a replacement at that name is left alone. A cleanup
failure produces a runtime diagnostic. Cleanup can remove read-only entries in the
owned temporary tree.

`Keep` leaves the entry at its reserved path. `Publish` requires an unused
destination on the same filesystem. On success, `Path` returns the published
path and scope exit leaves the destination in place. A collision returns
`AlreadyExists` and the original entry is still eligible for cleanup.

For a large replacement, create a temporary file and write it in blocks.
Close the writer before calling `PublishReplacingDurable`. The destination
must be an existing writable regular file on the same filesystem. The
replacement preserves access permissions and synchronizes the staged data.
If synchronization fails after the rename, `Path` still reports the new
location.

```pascal
program TempExample;

uses Std.Io.Fs.File as File;
uses Std.Io.Fs.Temp as Temp;

begin
  using const Scratch: Temp.Entry := Temp.CreateFile('.', 'example-').Unwrap();
  const ScratchPath: string := Temp.Path(Scratch).Unwrap();
  discard File.WriteText(ScratchPath, 'Temporary contents').Unwrap();
end;

end program;

```

Source [Std.Io.Fs.Temp](../../../../../src/fpas/std/io/fs/temp.fpas).
Test [Filesystem operations](../../../../../tests/fpas/std/io/fs/filesystem.fpas).

# `Std.Io.Fs.Link`

Import as `uses Std.Io.Fs.Link as Links;`. Each routine returns a
`result` with [`Fs.IoError`](../fs.md).

| Routine | Result on success |
| --- | --- |
| `ReadTarget(Path)` | The stored target path of the symbolic link |
| `CreateSymbolic(Path, Target, Kind)` | `Ok(true)` after creating the symbolic link |
| `CreateHard(Path, ExistingFile)` | `Ok(true)` after creating a new name for a regular file |

Pass `TargetKind.File` or `TargetKind.Directory` to `CreateSymbolic`.
Windows needs the expected type even if the target is absent.
POSIX supports the same target text for both kinds.
Relative target paths resolve from the directory that contains the link.
Creation reserves an unused name. An existing entry returns `AlreadyExists`.
Windows can return `AccessDenied` when symbolic-link creation is unavailable.

`ReadTarget` preserves relative target text and reads dangling links.
It also reads Windows junctions. A regular file returns `WrongType`.
On Windows it uses the print name when available and translates the NT
namespace prefix in a substitute name to Win32 extended path syntax.
Use `Fs.Stat` to describe the link itself and `Fs.StatTarget` to describe
the resolved target.

A hard link shares the file identity and contents of `ExistingFile`.
The two paths must use the same filesystem. Use `File.Delete` to remove a
file name or a symbolic link.

Run the example in a directory that contains a regular file named `report.txt`.
The name `latest.txt` must be available.

```pascal
program LinkExample;

uses Std.Io.Fs as Fs;
uses Std.Io.Fs.Link as Links;

begin
  discard Links.CreateSymbolic('latest.txt', 'report.txt', Links.TargetKind.File).Unwrap();
  const Target: Fs.EntryInfo := Fs.StatTarget('latest.txt').Unwrap();
  if Target.Kind <> Fs.EntryKind.RegularFile then
    panic('Expected a regular report file');
  end if;
end;

end program;

```

Source [Std.Io.Fs.Link](../../../../../src/fpas/std/io/fs/link.fpas).
Test [Filesystem operations](../../../../../tests/fpas/std/io/fs/filesystem.fpas).

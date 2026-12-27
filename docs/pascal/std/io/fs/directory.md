# `Std.Io.Fs.Directory`

Import as `uses Std.Io.Fs.Directory as Dir;`. Operations return a `result` with
[`Fs.IoError`](../fs.md).

| Function | Behavior |
| --- | --- |
| `Create(Path)` | Create one directory under an existing parent |
| `CreateAll(Path)` | Create missing directories and accept an existing directory |
| `List(Path)` | Return immediate entry names as `array of string` in filesystem order |
| `Open(Path)` | Open a cursor over immediate entries |
| `OpenTree(Path)` | Open a depth-first cursor over descendants |
| `Next(Input)` | Read the next entry or return `None` at EOF |
| `NextMatching(Input, Pattern)` | Read the next entry whose name matches the pattern |
| `SkipDescendants(Input)` | Skip the subtree of the directory returned most recently |
| `MatchesPath(Relative, Pattern, Rules)` | Match a relative path by component |
| `NextMatchingPath(Input, Pattern)` | Find the next matching relative path using native separators |
| `Matches(Name, Pattern)` | Match a name with the same pattern rules |
| `Move(Source, Destination)` | Rename a directory to a new path on the same filesystem |
| `CopyTree(Source, Destination)` | Copy a directory tree of regular files to a new path |
| `Delete(Path)` | Remove an empty directory or return `NotEmpty` |
| `DeleteTree(Path)` | Remove a tree and unlink symlinks encountered in the tree |

Listings omit the `.` and `..` entries and return `InvalidText` for names
that cannot be represented as UTF-8. Successful mutations return `Ok(true)`.
`CreateAll` and `DeleteTree` can leave partial changes after a failure.
Recursive deletion returns `Limit` when the tree exceeds 256 levels.

## Enumerate entries

Bind a `Cursor` with `using const`. The runtime closes its directory handles at
scope exit. `Next` returns `Ok(Some(Entry))` or `Ok(None)` at EOF.
To list names from an open directory handle, use [`ListAt`](file.md#open-relative-to-a-directory).
An `Entry` has `Name`, `Path`, `RelativePath`, `Kind`, `Size`, and `ModifiedAt`.
`Size` is the regular file size in bytes (zero for other entries).
`ModifiedAt` is the last modification time when the host reports it during enumeration.
`Path` includes the input directory. `RelativePath` starts below it.
The cursor reports symbolic links as entries and skips traversal through them.
The starting path must resolve to a directory with a final segment of kind `Directory`.
Recursive enumeration returns `Limit` when it exceeds 256 open levels.
Enumeration observes filesystem changes as it advances.

Patterns match the entire entry name and are case-sensitive on all platforms.
`*` matches zero or more Unicode scalars. `?` matches one Unicode scalar.
Every other character matches itself. A filter applies to returned entries
and leaves the depth-first traversal order intact. Call `SkipDescendants`
after `Next` returns a directory and before fetching the next entry. It succeeds as a no-op if descent is not pending. In a path pattern, `**` as a complete
component matches zero or more components. Other components use `Matches`.
Use slash separators in patterns on both platforms. Windows also accepts
backslashes in the relative path being matched.

```pascal
program ListSources;

uses Std.Console as Console;
uses Std.Io.Fs.Directory as Dir;

begin
  using const Entries: Dir.Cursor := Dir.OpenTree('.').Unwrap();
  while true do
    case Dir.NextMatching(Entries, '*.fpas').Unwrap() of
      when None:
        break;
      when Some(const Item: Dir.Entry):
        Console.WriteLn(Item.RelativePath);
    end case;
  end while;
end;

end program;

```

## Copy or rename a tree

`Move` and `CopyTree` return `AlreadyExists` if the destination exists.
`Move` returns `CrossDevice` when the source and destination are on separate
filesystems. The filesystem must support exclusive directory rename.
On Windows an open child file can temporarily block a directory move.
The runtime retries a sharing or access failure up to 12 times at 10 ms intervals.
It keeps the same directory handle and never replaces an existing destination.

`CopyTree` reads the source incrementally. It copies regular files in blocks
and creates directories under a temporary directory beside the destination.
It publishes the complete tree with one exclusive rename. Cleanup removes the
staging tree on failure. Empty directories are included. Copy depth is limited
to 250 levels.

`CopyTreeWith(Source, Destination, Options)` accepts `CopyOptions` with
`PreserveLinks`, `PreserveTimes`, `PreserveExecutable`, `PreservePermissions`,
`PreserveAttributes`, and `PreserveHardLinks` flags. `PreserveLinks` copies
symbolic links using their stored target paths. Links stay leaves in the
copied tree. `PreserveTimes` copies access and modification times on regular
files and directories. `PreserveExecutable` copies the presence of execute
permission where the filesystem exposes it. The default disables all flags
and rejects symlinks. Special entries return `WrongType`. New entries inherit
permissions from the creation operations. The temporary root uses the
permissions of [Temp](temp.md).

`PreservePermissions` copies POSIX access mode bits and ACLs or the Windows
DACL. On Linux it also copies default directory ACLs. The POSIX owner and
special mode bits stay as set by the creation operations. `PreserveAttributes`
copies read-only and the Windows hidden flag. When both flags are set on
POSIX, the access mode determines whether the entry is read-only.
`PreserveHardLinks` uses the source identity to link paths inside the new
copy. The copied files have their own identity.

Source [Std.Io.Fs.Directory](../../../../../src/fpas/std/io/fs/directory.fpas).
Tests [Filesystem operations](../../../../../tests/fpas/std/io/fs/filesystem.fpas),
[extended I/O](../../../../../tests/fpas/std/io/fs/complete.fpas)
and [a move during a child read](../../../../../tests/fpas/std/io/fs/move.fpas).

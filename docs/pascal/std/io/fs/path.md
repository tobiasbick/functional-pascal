# `Std.Io.Fs.Path`

Import as `uses Std.Io.Fs.Path as Paths;`. The path operations work on strings.
Pass `Paths.Style.Posix` or `Paths.Style.Windows` to select the rules explicitly.
`Paths.NativeStyle()` selects the rules for the running runtime.

| Function | Result |
| --- | --- |
| `Normalize(Raw, Rules)` | A lexical path with repeated separators and `.` removed and eligible `..` components folded. |
| `IsAbsolute(Raw, Rules)` | Whether the path is fully qualified under the selected rules. |
| `Join(Base, Relative, Rules)` | The normalized path assembled from both operands. An absolute second path selects its own location. |
| `RelativeTo(Base, Target, Rules)` | An `option of string` containing the lexical path from directory `Base` to `Target` |
| `Parent(Raw, Rules)` | The parent of the normalized path, or an empty string for a single relative component. Roots are their own parents. |
| `Name(Raw, Rules)` | The final component of the normalized path. Roots and the empty input have no name. |
| `Stem(Raw, Rules)` | The name with its last extension removed. |
| `Extension(Raw, Rules)` | The last extension including its dot, or an empty string when absent. A leading dot alone marks a name such as `.profile`. |

POSIX treats a backslash as part of a name. Windows accepts both separators.
Lexical operations emit `/` for ordinary Windows paths and preserve backslashes
in verbatim Windows paths. A drive root such as `C:/` and a UNC share such as
`//server/share/` are absolute. `C:file` is relative to the current directory on
drive C, and `/file` is relative to the root of the current volume. When
joining, a root-relative path uses the base volume. A drive-relative path
can use base components when both operands name the same drive.

`RelativeTo` returns `Some('.')` for the same directory. It returns `None`
for incompatible roots or when an unnamed ancestor prevents a relative path.
Relative operands share the same starting directory. On Windows, volume names
use ASCII case folding. Ordinary and verbatim drive and UNC forms share roots.
Path components retain case, including on Windows.
The lexical parser scans UTF-8 bytes for ASCII separators and dot components.
It decodes text at component boundaries.

## Resolve native paths

Use [Resolve.Planned](resolve.md) for a path that can have missing components.

| Function | Result |
| --- | --- |
| `Absolute(Raw)` | An absolute path based on the process working directory |
| `Canonical(Raw)` | The absolute path of the existing entry reached through the filesystem |

Both return a `result of (string, Fs.IoError)` and use native path rules.
`Absolute` applies lexical path rules and accepts proposed paths.
`Canonical` follows symlinks, including in intermediate directories.
The queried entry must exist. A missing entry returns `NotFound`.
An empty input returns `InvalidPath` in both routines.

Windows applies drive and current-directory rules through the OS.
`Canonical` returns an extended Windows path, which file operations accept.
Use [`Fs.Stat`](../fs.md) to inspect entry metadata.

```pascal
program ShowCanonicalDirectory;

uses Std.Console as Console;
uses Std.Io.Fs.Path as Paths;

begin
  Console.WriteLn(Paths.Canonical('.').Unwrap());
end;

end program;

```

Source files

- [Path operations](../../../../../src/fpas/std/io/fs/path.fpas)
- [Root parsing and volume comparison](../../../../../src/fpas/std/io/fs/path/roots.fpas)

Tests [Path operations](../../../../../tests/fpas/std/io/fs/path.fpas)
and [Filesystem operations](../../../../../tests/fpas/std/io/fs/filesystem.fpas).

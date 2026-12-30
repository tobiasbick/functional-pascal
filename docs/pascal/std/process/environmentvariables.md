# `Std.Process.EnvironmentVariables`

Capture a read-only, sorted snapshot of the process environment.
Import the unit with `uses Std.Process.EnvironmentVariables as Environment;`.

Use [`Std.Process.Environment(Name)`](../process.md) to look up a single variable by name.
Use [`Std.Process.Child`](child.md) to override variables for a child process.
Never log a captured snapshot because environment variables can contain secrets.

## Types

| Type | Description |
| --- | --- |
| `PlatformRules` | `CaseSensitive` (Linux/POSIX) or `CaseInsensitiveAscii` (Windows) |
| `Entry` | Record with `public Name: string` and `public Value: string` |
| `SnapshotError` | `Unavailable(Code: int32)` when the host cannot supply the environment block |
| `Snapshot` | Immutable snapshot with private storage |

## Constructors and methods

| Routine | Behavior |
| --- | --- |
| `Snapshot.Capture()` | Reads the current process environment using the target's `PlatformRules` |
| `Snapshot.FromRawEntries(RawEntries, Rules)` | Parses synthetic `'NAME=VALUE'` entries under `Rules` |
| `Snap.Get(Name)` | Returns `Some(Value)` under `Snap.Rules()`, or `None` if absent |
| `Snap.Contains(Name)` | Returns whether `Name` is present under `Snap.Rules()` |
| `Snap.Count()` | Returns the number of unique valid entries |
| `Snap.SkippedCount()` | Returns the number of skipped malformed, hidden, or unrepresentable entries |
| `Snap.Entries()` | Returns an independent copy of entries in canonical sorted order |
| `Snap.Rules()` | Returns the matching rules of the snapshot |

## Parsing and platform rules

- Each raw entry splits at the first `'='` byte. Values can be empty and can contain `'='`.
- Entries without `'='` are skipped and counted in `SkippedCount()`.
- Entries with an empty name (including Windows hidden drive-cwd entries such as `'=C:=C:\work'`) are skipped and counted in `SkippedCount()`.
- Unrepresentable text (invalid UTF-16 surrogates on Windows or invalid UTF-8 on Linux) is skipped and counted in `SkippedCount()`.
- Under `CaseInsensitiveAscii`, ASCII `'A'..'Z'` folds to `'a'..'z'` for matching and sorting. Non-ASCII bytes are unchanged.
- When duplicate keys occur under `Rules`, the last entry wins and keeps its original `Name` casing.
- Entries are sorted in ascending byte order of their normalized key so iteration is deterministic.

## Host capture

- **Windows**: calls `GetEnvironmentStringsW()` and frees the block with `FreeEnvironmentStringsW()` in a scoped guard. Walks the double-NUL-terminated UTF-16 block with strict surrogate validation. Uses `PlatformRules.CaseInsensitiveAscii`.
- **Linux**: opens `libc.so.6` with `Std.Interop.C.Open` in a scoped guard, resolves `environ`, and reads the NULL-terminated vector of `char *`. Validates each entry with `Std.Text.Utf8.Decode`. Uses `PlatformRules.CaseSensitive`.
- **Other targets**: returns `Error(SnapshotError.Unavailable(0))`.

## Example

```pascal
program EnvLookup;

uses Std.Console as Console;
uses Std.Process.EnvironmentVariables as Environment;

begin
  const Snap: Environment.Snapshot := Environment.Snapshot.FromRawEntries(
    ['Path=first', 'PATH=second', '=C:=C:\work', 'MALFORMED'],
    Environment.PlatformRules.CaseInsensitiveAscii
  );
  if Snap.Contains('path') then
    Console.WriteLn($"count={Snap.Count()}, skipped={Snap.SkippedCount()}");
  end if;
end;

end program;

```

## Sources and tests

- Source: [Std.Process.EnvironmentVariables](../../../../src/fpas/std/process/environmentvariables.fpas)
- Tests: [environmentvariables.fpas](../../../../tests/fpas/std/process/environmentvariables.fpas) in [process-tests.fpasproj](../../../../tests/fpas/std/process-tests.fpasproj)

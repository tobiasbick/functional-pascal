# `Std.Process.Directories`

Look up standard user and temporary directory paths without creating them.
Import the unit with `uses Std.Process.Directories as Directories;`.
Use [`Std.Io.Fs.Temp`](../io/fs/temp.md) to create temporary files or directories.

This unit returns host paths only.
Callers append application names and choose directory permissions.

## Routines

| Routine | Result |
| --- | --- |
| `Get(Kind: Purpose)` | `result of (string, DirectoryError)` for the requested purpose |
| `Home()` | User home directory |
| `Config()` | User configuration directory |
| `Cache()` | User cache directory |
| `State()` | User persistent state directory |
| `Temp()` | Temporary directory path |

Each successful result is a non-empty, valid UTF-8, absolute path without NUL bytes.
No routine creates, verifies, or changes directory permissions on disk.

## Fallback order

### Windows

Windows uses `SHGetKnownFolderPath` with `KF_FLAG_DONT_VERIFY` and `CoTaskMemFree` in a scoped guard.
`GetTempPathW` dynamically grows its wide-character buffer if needed.
Wide strings are decoded strictly from UTF-16 so invalid surrogate pairs become `HostValue.Invalid`.

| Purpose | Fallback order |
| --- | --- |
| `Home` | `FOLDERID_Profile` -> `USERPROFILE` -> `HOMEDRIVE` + `HOMEPATH` |
| `Config` | `FOLDERID_RoamingAppData` -> `APPDATA` |
| `Cache` | `FOLDERID_LocalAppData` -> `LOCALAPPDATA` |
| `State` | `FOLDERID_LocalAppData` -> `LOCALAPPDATA` |
| `Temp` | `GetTempPathW` -> `TMP` -> `TEMP` |

### Linux

Linux reads environment variables with `Std.Process.Environment(Name)`.
It falls back to `getpwuid_r(getuid())` only when `HOME` is missing, empty, or denied.
The `getpwuid_r` buffer grows on `ERANGE` up to 64 KiB.

| Purpose | Fallback order |
| --- | --- |
| `Home` | `$HOME` -> `passwd` (`pw_dir`) |
| `Config` | `$XDG_CONFIG_HOME` -> `<Home>/.config` |
| `Cache` | `$XDG_CACHE_HOME` -> `<Home>/.cache` |
| `State` | `$XDG_STATE_HOME` -> `<Home>/.local/state` |
| `Temp` | `$TMPDIR` -> `/tmp` |

## Validation and error rules

Selection logic lives in `Std.Process.Directories.Select`, separate from host reads.

- Missing or empty candidates fall through to the next source.
- Empty `HOMEDRIVE` or `HOMEPATH` skips the combined fallback.
- On Linux, a relative `XDG_CONFIG_HOME`, `XDG_CACHE_HOME`, or `XDG_STATE_HOME` value is ignored per the XDG Base Directory Specification and falls back to `<Home>/<subdir>`.
- Other relative values (including Windows drive-relative paths such as `C:dir` and root-relative paths such as `\dir`) return `DirectoryError.RelativePath`.
- Embedded NUL bytes, invalid UTF-8, or invalid UTF-16 return `DirectoryError.InvalidText`.
- `AccessDenied` and `Other(Code)` errors are remembered and returned if no later fallback succeeds.
- If all sources are missing or empty, selection returns `DirectoryError.NotFound`.
- Targets without a mapping return `DirectoryError.Unsupported`.

| Error variant | Meaning |
| --- | --- |
| `NotFound` | No host source supplied a usable path |
| `RelativePath` | The selected path is not absolute under the target rules |
| `InvalidText` | The selected path contains invalid text or a NUL byte |
| `AccessDenied` | The host denied access and no fallback succeeded |
| `Unsupported` | The target operating system has no directory mapping |
| `Other(Code: int32)` | The host returned another native failure code |

Path absoluteness uses [`Std.Io.Fs.Path.IsAbsolute`](../io/fs/path.md).

## Example

```pascal
program ShowDirectories;

uses Std.Console as Console;
uses Std.Process.Directories as Directories;

begin
  case Directories.Config() of
    when Ok(const ConfigDir: string):
      Console.WriteLn(ConfigDir);
    when Error(_):
      Console.WriteErrorLn('Configuration directory is unavailable.');
  end case;
end;

end program;

```

## Sources and tests

- Public API: [Std.Process.Directories](../../../../src/fpas/std/process/directories.fpas)
- Host reads: [Std.Process.Directories.Host](../../../../src/fpas/std/process/directories/host.fpas)
- Pure selection: [Std.Process.Directories.Select](../../../../src/fpas/std/process/directories/select.fpas)
- Tests: [directories.fpas](../../../../tests/fpas/std/process/directories.fpas) in [process-tests.fpasproj](../../../../tests/fpas/std/process-tests.fpasproj)
- Private selection probe: [directories_select.fpas](../../../../tests/native/system/directories_select.fpas)
- Native encapsulation and SDK parity tests: [system.fpas](../../../../tests/native/system/system.fpas) in [native-tests.fpasproj](../../../../tests/native/native-tests.fpasproj)

See [Std.Process](../process.md) for single-variable environment lookup.

# Native runtime archive

The SDK ships one static runtime archive for its target. On Windows the file is
`runtime/windows-x86_64.fpar`. On Linux it is `runtime/linux-x86_64.fpar`.
On FreeBSD it is `runtime/freebsd-x86_64.fpar`.
FPAS checks the installed archive's fingerprint before it reuses an executable.
When compilation needs the runtime, FPAS decodes the archive and links only reachable members.
The SDK stores [standard-library unit objects](unit-objects.md) separately in `std/`.

## Build and rebuild

[Stage 1](snapshot.md) checks and lowers the runtime sources once.
It generates the archive, then uses it to link the published compiler.
The development build installs that archive beside the runtime sources.
The [distribution build](distribution.md#verification) installs the byte-identical archive rebuilt by the native compiler.

`fpas env --json` reports the selected file in `runtimeArchive`.
With the default runtime root, FPAS uses the installed archive even when you override the standard-library root.
Ordinary builds can use a read-only SDK.
Run `fpas runtime build` to prepare a missing archive or validate an existing one.
Pass `--target TARGET` to build `windows-x86_64.fpar`, `linux-x86_64.fpar`, or `freebsd-x86_64.fpar` directly from FPAS source without an external cross C compiler.
After editing installed runtime sources, run `fpas runtime build --force` to rebuild the archive.
Writing the installed archive requires write access to the runtime directory.

Use `fpas runtime build --runtime-root ./runtime` to prepare a custom runtime.
Set `FPAS_RUNTIME_ROOT` to use the same runtime for commands in a development
shell. A build or test run prepares its selected archive on first use.
FPAS stores it under `--runtime-cache-dir`, with separate paths for each runtime and standard library root.
The flag and environment variable share an archive when they resolve to the same roots.
Before reusing a custom archive, FPAS checks the source inputs and compiler against the archive's input record.
An edit to a transitive runtime unit triggers a rebuild of the custom archive.
The compiler checks the new archive before replacing the file.
It writes the archive and its input record to temporary files beside their
destinations. It publishes each completed file with one rename.
The compiler [inlines small runtime routines](../compiler/native-backend.md#runtime-inlining) before it writes the members.
The archive content digest is part of the executable cache identity.
The [runtime override test](../../../../tests/native/toolchain/runtimesources.fpas) checks both ways to select the same archive.

## Members and references

Each routine has a qualified name, a raw ABI signature, an optional entry binding, machine code, and a writable storage size.
Branches within a member already have their final displacements. Other references use archive member IDs, text indices, ABI import IDs, or storage offsets.
A platform import identifies both the library and the symbol.
The writer stores the low 32 bits of [XXH64](../../std/bytes/xxh64.md) in an eight-byte little-endian word before the payload.
The checksum covers the entire payload with seed zero.
The payload starts with `FPAS ARC archive 4` and identifies the target.
The runtime ABI supports [wide field masks](../compiler/native-layout.md#object-kinds).
The linker reserves up to 16 MiB for writable runtime data.

The reader records each member offset relative to the end of the table of contents.
It decodes code and fixups only for selected members.
When the writer rebuilds an archive, it copies the original bytes of each unloaded member.
It encodes the current code and fixups of loaded members and recalculates the table of contents.

The compiler reserves the first routine slots in the program IR for member signatures. Each archived routine has zero IR instructions.
The linker starts from references emitted by program code and startup stubs. It copies each referenced member once and follows its fixups.
If an application imports a unit from the selected runtime tree, its declarations refer to the same archive slots.
FPAS checks the parameter modes and raw signature of each imported routine against the archive.
Calls and callback addresses use the selected application override or SDK default. Each retained storage site gets its own zero-initialized block.
Only the platform symbols referenced by retained code receive loader slots. See [reachable routines](../compiler/native-backend.md#reachable-routines).

## Verify archive member selection

Run this check on Windows x86-64, Linux x86-64, and FreeBSD x86-64. In WSL, use a checkout on the Linux file system.
Save this program as `clock.fpas` in a writable directory.

```pascal run
program ClockProbe;

uses Std.Time as Time;

begin
  const First: uint64 := Time.MonotonicMilliseconds().Unwrap();
  if Time.MonotonicMilliseconds().Unwrap() < First then
    panic('clock reversed');
  end if;
end;

end program;

```

```text stdout
```

1. Copy the SDK compiler to a separate directory. Copy its target archive into the sibling `runtime/` directory.
   Leave out the runtime sources and make the `runtime/` directory read-only.
2. Use the copied compiler to build the program. For example, run
   `fpas build --std-root SDK_STD --cache-dir clock-cache --progress=jsonl clock.fpas clock.exe 2>clock.jsonl`.
   Replace `SDK_STD` with the original SDK's `std/` path. Start with an empty cache and a new output path.
3. Run the executable. It must exit with status zero.
4. In the [symbol trace](../cli/cli-progress.md), check for `target.built` and a `native.routine.reused` event for `Native.Runtime.Host.Local.fpn_local_clock`.
   The trace must omit `Native.Runtime.Host.Filesystem.Contents.fpn_worker_fs_read`.
5. Inspect the executable with the command for its target. Check both imports in the same file.

| Target | Command | Required import | Import that must be absent |
| --- | --- | --- | --- |
| Windows | `dumpbin /imports clock.exe` | `GetTickCount64` | `ReadDirectoryChangesW` |
| Linux | `readelf -W -s --use-dynamic clock.exe` | `clock_gettime` | `inotify_add_watch` |
| FreeBSD | `readelf -W -s --use-dynamic clock.exe` | `clock_gettime` | `kevent` |

Change a line in the clock program and repeat the check with a new cache and output path.
The edited program must still link against the read-only archive.
The [runtime archive tests](../../../../tests/native/toolchain/runtimesources.fpas) check the symbol trace for both builds.

## Source

- [Archive format and reader](../../../../src/fpas/compiler/compiler/source/files/runtimearchive.fpas)
- [Machine code and fixup writer](../../../../src/fpas/compiler/compiler/backend/x64/archive/builder.fpas)
- [Runtime declarations in the program image](../../../../src/fpas/compiler/compiler/image/routines/runtimearchive.fpas)
- [Member selection and rebinding](../../../../src/fpas/compiler/compiler/backend/x64/archive/link.fpas)
- [Runtime archive selection, validation, and publication](../../../../src/fpas/compiler/compiler/output/runtimearchive.fpas)
- [Runtime archive unit tests](../../../../tests/fpas/compiler/unit/runtimearchive.fpas)

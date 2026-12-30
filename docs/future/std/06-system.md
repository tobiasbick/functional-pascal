# Phase 6. System services and synchronization

Add portable host operations with explicit ownership. Keep platform details behind the public FPAS units.
Use [phase 1](01-binary.md) for binary layouts and [phase 2](02-diagnostics.md) for measurements.

## 6.1. User directories and environment

Propose `Std.Process.Directories` for home, configuration, cache, persistent state and temporary paths.
Keep [temporary entry creation](../../pascal/std/io/fs/temp.md) in `Std.Io.Fs.Temp`.

1. Define a table for Windows known folders and Linux home and XDG directories.
   Record the native source, fallback order, missing value behavior and absolute path requirement for each purpose.
2. Separate selection from host reads. Test absent, empty, relative, inaccessible and invalid text values with synthetic inputs.
3. Return a path without creating directories. Leave application names and permission policy to callers.
4. Add a read-only environment snapshot to [Std.Process](../../pascal/std/process.md).
   Define platform-specific name comparison, duplicate handling and the behavior of unrepresentable entries.
   Keep [child overrides](../../pascal/std/process/child.md) separate. Never log the snapshot.

## 6.2. Std.Io.Fs.Mapping

Start with read-only ranges of regular files. Compare mapped and [positional reads](../../pascal/std/io/fs/file.md#positional-access).
Define a scoped mapping owner and checked operations that copy a requested range or load a scalar.

- Validate offset and length against the opened file and address width. Define an empty range without a native view.
- Align the native view to the host granularity. Expose only the requested logical bytes.
- Keep pointers private. Release the view before the mapping and file handles, including on partial acquisition failure.
- Establish how to prevent truncation while a view is live. Test concurrent changes in an isolated child process.
  Restrict the contract to controlled immutable files where the host cannot protect arbitrary mappings.
- Add writable views only after defining exclusive access, visibility, flush errors and durability.
  Keep explicit flush separate from scope cleanup.

## 6.3. Std.Memory.Shared

1. Define separate create-exclusive and open-existing operations for a bounded, user-scoped region.
   Record who can open it, who removes its name and how existing views survive owner exit on each target.
2. Use a fixed header with a version, capacity and initialization state.
   Validate the actual region size before reading the header. Reject unknown versions and incomplete initialization.
3. Specify publication and synchronization across processes. Verify host support for aligned operations and memory ordering.
   [Task atomics](../../pascal/std/execution/atomics.md) alone do not establish this contract.
4. Start with one writer and one reader. Transfer length-delimited bytes with explicit ownership of each turn.
   Exclude managed references and process-local pointers from the shared layout.
5. Test duplicate creation, permission failure, size mismatch, peer exit during publication and reopening after cleanup.

## 6.4. Synchronization within a process

Use [tasks](../../pascal/std/execution/tasks.md), [mailboxes](../../pascal/std/execution/mailboxes.md) and
[actors](../../pascal/std/execution/actors.md) where their existing contracts fit.
Add independently useful primitives under `Std.Execution`. Keep task combinators with `Std.Execution.Tasks`.

| Step | Contract | Focused test |
| --- | --- | --- |
| Mutex | One scoped guard owns access. Define re-entry behavior and release on cancellation. | Cancel before and after acquisition. Verify exactly one release. |
| Semaphore | Acquire a positive permit count up to capacity. Release through a scoped permit. | Cancel the first queued request. Verify the next eligible waiter advances. |
| Latch and barrier | A latch opens once. A barrier starts a new generation after all participants arrive. | Cancel one participant and report a broken generation to its peers. |
| WaitAny | Register multiple sources under one deadline and remove all losing registrations. | Trigger two sources together and check the documented tie rule. |
| Race | Return the first completed outcome. Cancel and join siblings before returning. | Exercise failure, cancellation, a pending sibling and simultaneous completion. |
| SingleFlight | Share one in-progress result per key. Remove it after completion. | Cancel one follower and verify the remaining callers still receive the result. |

Define admission order, timeout units and shutdown for each wait.
Use scheduler wakeups without idle polling. Preserve task cancellation and deadlock diagnostics.
Test with one worker and several workers. Keep a runtime fault distinct from a returned error.

## Completion

Run two-process tests and record the target-specific lifecycle for each resource.
Compare mapped and ordinary reads for small and large files. Measure idle CPU use and wake latency under contention.
Check that repeated timeouts leave no wait registrations, live views, handles or names behind.
Apply the [shared checklist](verification.md) before [phase 7](07-testing.md).

## Delivered status

Implemented and verified natively on `windows-x86_64` and `linux-x86_64` (WSL2 Ubuntu):

- **6.1 [Std.Process.Directories](../../pascal/std/process/directories.md) and [Std.Process.EnvironmentVariables](../../pascal/std/process/environmentvariables.md)**:
  Implemented user directory lookup (`Home`, `Config`, `Cache`, `State`, `Temp`) with Windows Known Folders and Linux XDG/passwd fallback order without creating directories.
  Kept pure selection logic in private `Std.Process.Directories.Select`, separate from host reads.
  Added a sorted, read-only environment snapshot in `Std.Process.EnvironmentVariables` with target-specific matching rules, last-entry-wins duplicates, and `SkippedCount()` for malformed or unrepresentable entries.
  Renamed the snapshot unit from `Std.Process.Environment` to `Std.Process.EnvironmentVariables` so it does not shadow `fpas doc Std.Process.Environment` for the intrinsic lookup routine.
- **6.2 [Std.Io.Fs.Mapping](../../pascal/std/io/fs/mapping.md)**:
  Implemented scoped `ReadMapping` and exclusive `WriteMapping` owners with private handles and pointers, allocation-granularity alignment, empty ranges without native views, checked byte/scalar access, and explicit `Flush`.
  Optimized `ReadBytes` with `array.Generate` (eliminating zero-fill in `--release`, improving 4 MiB reads 3.04×) and `WriteBytes` with 8-byte little-endian `uint64` stores on `x86_64`.
- **6.3 [Std.Memory.Shared](../../pascal/std/memory/shared.md)**:
  Implemented create-exclusive and open-existing bounded, user-scoped shared memory regions with a 64-byte aligned header (`Magic`, `Version`, `InitState`, `TurnState`, `Capacity`, `PayloadLength`, `Sequence`, `WriterPid`, `Flags`).
  Uses `Runtime.Memory` cross-process atomics (`LOCK CMPXCHG`, `MFENCE`, acquire-release loads/stores) and `CpuPause` backoff for single-writer, single-reader turn-based byte transfer.
  Verified across two processes, including duplicate creation, size mismatch, peer exit, and reopening after cleanup.
- **6.4 [Mutex](../../pascal/std/execution/mutex.md), [Semaphore](../../pascal/std/execution/semaphore.md), [Barrier](../../pascal/std/execution/barrier.md), [SingleFlight](../../pascal/std/execution/singleflight.md), and [Tasks combinators](../../pascal/std/execution/tasks.md)**:
  Implemented FIFO non-reentrant `Mutex`, FIFO counting `Semaphore`, one-shot `Latch`, cyclic `Barrier`, keyed `SingleFlight`, `Tasks.WaitAny`, and `Tasks.Race`.
  Uses scheduler wakeups without idle polling, preserves task cancellation and deadlock diagnostics, and cleans up registrations on exit.
  Fixed two defects found during verification:
  - Added `Types.KindAtomic` to the `Expose` list in `Arc.Before` ([arc.fpas](../../../src/fpas/compiler/compiler/backend/x64/machine/arc.fpas)) so `--release` builds do not drop `Atomics.U64` cells stored in `release` records (`FP5101`).
  - Updated `RaceIndex` ([combinators.fpas](../../../src/fpas/std/execution/tasks/combinators.fpas)) to join each signaled child handle and drain queued completion notices before re-polling, eliminating a 4-worker lost wakeup.

### Target lifecycles

| Resource | Windows x86-64 | Linux x86-64 |
| --- | --- | --- |
| User directories | `SHGetKnownFolderPath(..., KF_FLAG_DONT_VERIFY)` and `GetTempPathW` with environment fallbacks; strict UTF-16 decode | `Std.Process.Environment(Name)` and `getpwuid_r` fallback for `HOME`; XDG relative values ignored |
| Environment snapshot | `GetEnvironmentStringsW` / `FreeEnvironmentStringsW`; `CaseInsensitiveAscii` | `libc.so.6` `environ` via `Std.Interop.C.Open`; `CaseSensitive` |
| File mapping (read) | `GENERIC_READ` with `FILE_SHARE_READ` (blocks concurrent write/truncation) | `O_RDONLY \| O_NOFOLLOW \| O_CLOEXEC` (cannot stop external truncation; use immutable files) |
| File mapping (write) | `dwShareMode = 0` (exclusive); `FlushViewOfFile` + `FlushFileBuffers` | `O_RDWR \| O_NOFOLLOW \| O_CLOEXEC` + `flock(LOCK_EX \| LOCK_NB)`; `msync(MS_SYNC)` + `fsync` |
| Shared memory object | `Local\fpas-shm-<Name>`; deleted when last handle closes; `Unlink` is a no-op | `/fpas-shm-<uid>-<Name>` (mode `0600`); caller removes name with `Unlink`; live mappings survive unlink |
| Shared memory size check | `VirtualQuery` (`RegionSize >= 64 + Capacity`) | `fstat` (`st_uid == getuid()`, `st_size >= 64 + Capacity`) |

### Test verification

| Target | Command / suite | Result |
| --- | --- | --- |
| Windows x86-64 | `.\build.ps1 test --all` (pre-rename/pre-RaceIndex baseline) | CTest `8/8`, workspace check `106 s`, `4181 passed, 3 failed` (zero timeouts; fixed `DeadBuildTargetIsPrunedAndPublicProcessAndTimeApisWork` and `RaceSuccessErrorPendingSiblingSingleAndMultiWorker`, plus expected dev-vs-release `PublishedCompilerReproducesItself`) |
| Windows x86-64 | `bin\fpas.exe test tests\fpas\compiler\unit\compiler-tests.fpasproj --filter DeadBuildTargetIsPrunedAndPublicProcessAndTimeApisWork` | `1 passed, 0 failed` (`1297 ms`) |
| Windows x86-64 | `bin\fpas.exe test tests\fpas\compiler\unit\compiler-tests.fpasproj --filter Doc` | `136 passed, 0 failed` (includes `docs/pascal/std/process` `5125 ms` and `docs/pascal/std/execution` `8485 ms`) |
| Windows x86-64 | `bin\fpas.exe test tests\fpas\std\process-tests.fpasproj` | `6 passed, 0 failed` |
| Windows x86-64 | `bin\fpas.exe test tests\fpas\std\execution-tests.fpasproj` | `22 passed, 0 failed` (`RaceCancelsAlreadySleepingSiblingPromptlyMultiWorker` `47 ms`) |
| Windows x86-64 | `bin\fpas.exe test tests\native\native-tests.fpasproj --filter Tests.Native.System` | `4 passed, 0 failed` |
| Windows x86-64 | `bin\fpas.exe test tests\native\native-tests.fpasproj --filter Mapping` / `Shared` / `ExposesAtomicCellsStoredInReleaseRecords` | `6 passed, 0 failed` / `22 passed, 0 failed` / `1 passed, 0 failed` |
| Windows x86-64 | `bin\fpas.exe check fpas.workspace` | `114/114` passed (`415765 ms`, exit `0`) |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/fpas/compiler/unit/compiler-tests.fpasproj --filter DeadBuildTargetIsPrunedAndPublicProcessAndTimeApisWork` | `1 passed, 0 failed` (`1525 ms`) |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/fpas/std/process-tests.fpasproj` | `6 passed, 0 failed` |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/fpas/std/execution-tests.fpasproj` | `22 passed, 0 failed` (`RaceCancelsAlreadySleepingSiblingPromptlyMultiWorker` `23 ms`) |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/native/native-tests.fpasproj --filter Tests.Native.System` | `4 passed, 0 failed` |
| Linux x86-64 (WSL2) | Doc examples (`docs/pascal/std/process`, `docs/pascal/std/execution`) | `1 passed, 0 failed` (`4133 ms`), `1 passed, 0 failed` (`7196 ms`) |
| Linux x86-64 (WSL2) | `./build.sh test --all` | CTest `8/8` (`8.24 sec`), workspace check `111 s`, `4201 passed, 1 failed` (only expected dev-vs-release `PublishedCompilerReproducesItself` `222070 ms`, zero timeouts) |

### Benchmarks (`benchmarks/runner/benchmarks.fpasproj -- --only system --iterations 3 --warmup 1`)

All 10 cases produced matching checksums across Windows (`1.1 MiB` binary) and Linux (`1.0 MiB` binary).
Direct `--summary` runs measured `sync-idle-cpu` idle wait cost as `cpu_ms=0.000 wall_ms=120.709` on Windows and `cpu_ms=0.349 wall_ms=101.212` on Linux.

| Case | Win Median | Win CPU | Win RSS | Win Alloc | Linux Median | Linux CPU | Linux RSS |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `map-read-4k` | `68.193 ms` | `62.500 ms` | `11.9 MiB` | `15.2 MiB` | `28.238 ms` | `27.847 ms` | `7.0 MiB` |
| `pos-read-4k` | `88.326 ms` | `78.125 ms` | `11.9 MiB` | `14.4 MiB` | `21.966 ms` | `21.214 ms` | `7.0 MiB` |
| `map-read-4m` | `125.654 ms` | `93.750 ms` | `19.9 MiB` | `76.1 MiB` | `104.033 ms` | `103.321 ms` | `18.9 MiB` |
| `pos-read-4m` | `75.919 ms` | `78.125 ms` | `12.0 MiB` | `76.3 MiB` | `26.815 ms` | `26.356 ms` | `7.0 MiB` |
| `mutex-contend` | `87.860 ms` | `93.750 ms` | `12.2 MiB` | `32.1 MiB` | `91.409 ms` | `90.789 ms` | `7.7 MiB` |
| `sem-contend` | `85.146 ms` | `78.125 ms` | `12.3 MiB` | `29.6 MiB` | `87.254 ms` | `86.376 ms` | `7.8 MiB` |
| `barrier-cycle` | `31.495 ms` | `31.250 ms` | `12.3 MiB` | `7.6 MiB` | `23.606 ms` | `23.179 ms` | `7.8 MiB` |
| `waitany-wake` | `53.204 ms` | `46.875 ms` | `12.2 MiB` | `5.5 MiB` | `32.926 ms` | `32.436 ms` | `7.8 MiB` |
| `sync-idle-cpu` | `135.583 ms` | `0.000 ms` | `7.9 MiB` | `40.5 KiB` | `102.794 ms` | `2.007 ms` | `3.7 MiB` |
| `shm-turn` | `30.955 ms` | `31.250 ms` | `12.3 MiB` | `8.8 MiB` | `19.950 ms` | `19.477 ms` | `7.0 MiB` |

### Remaining limits

- `map-read-4m` remains slower than `pos-read-4m` because `Std` and `Std.Interop.C` lack a bulk native-memory copy into a newly allocated packed `array of uint8`; `array.Generate` avoids zero-fill only in `--release`.
- On Linux, `Std.Io.Fs.Mapping` cannot prevent external truncation of arbitrary files (`SIGBUS`); restrict read mappings to controlled immutable files.
- `Std.Memory.Shared` supports one writer and one reader per region; a peer that crashes while holding an active turn (`1` or `3`) leaves the turn occupied until timeout.
- See [language-gaps.md](../language-gaps.md) for `escaping` callable placement, generic type aliases, parameter shadowing, generic `error` types, bulk native-to-array copy, and the intrinsic `Std.Process.Environment` routine name collision.

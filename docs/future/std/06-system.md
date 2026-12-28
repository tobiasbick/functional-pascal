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

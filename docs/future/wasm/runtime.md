# Phase 3. Run managed programs and WASI commands

Extend the [freestanding backend](backend.md) in three steps.
Keep the managed runtime independent of the host interface. Select the adapter with the [build target](targets.md).

## Step 1. Run managed code without imports

Build the required [runtime routines](../../pascal/program-structure/compiler/compiler-ir.md#runtime-routines) from FPAS source.
Replace native process startup, thread identity and termination. Reuse the [page supplier](backend.md#linear-memory) from Phase 2.
Use one execution state per instance. Initialize globals before user code and release them at program shutdown.

- Connect [automatic reference counting](../../pascal/program-structure/compiler/native-heap.md#reference-counts) (ARC), scoped owners, borrows and cycle collection to the shadow frames.
  Keep live references visible at every allocation, call and failure site.
- Exercise strings, arrays, dictionaries, records and closures. Check indirect calls and captured references after heap growth.
- Reuse the numeric runtime for wide integers, decimal and floating-point formats that need software support.
- Keep the [failure record](backend.md#entry-points) available during unwinding.
  Write the primary failure, source location and routine first. Append related cleanup failures while space remains.
  Indicate truncation and keep UTF-8 sequences intact.
- Provide test access to live managed bytes and page reuse. Account for retained global state separately from leaks.
  At shutdown, release all managed values on success and on a checked FPAS failure.

## Step 2. Add the WASI command interface

Use [WASI Preview 1](https://github.com/WebAssembly/WASI/tree/wasi-0.1) for `wasi-wasm32`.
Export `memory` and a parameterless `_start` with no result. Omit an automatic start section.
Only import operations the program needs from `wasi_snapshot_preview1`.

First support standard output, standard error, arguments and exit status.
Provide `copysign` for [text formatting](../../../src/fpas/std/text/format/scale.fpas) before checking the console units.
Separate standard streams from the pipe operations in [Std.Io.Streams](../../../src/fpas/std/io/streams.fpas).
Run the [console and image checks](verification.md#phase-3-managed-runtime-and-wasi) before adding directory and file access.

| FPAS service | WASI operations | Required behavior |
| --- | --- | --- |
| Console and byte streams | `fd_write`, `fd_read` | Handle short transfers, EOF and errors. Stop if a write makes no progress. |
| Arguments | `args_sizes_get`, `args_get` | Skip the executable name. Keep empty arguments, ordering and UTF-8 text. |
| Exit status | `proc_exit` | Finish cleanup and diagnostics first. A runtime failure overrides the requested exit code. |
| Environment | `environ_sizes_get`, `environ_get` | Distinguish missing values from invalid text. |
| Clocks | `clock_time_get` | Select the correct clock and convert units with checked arithmetic. |
| Random bytes | `random_get` | Propagate failure. Never substitute deterministic bytes. |
| Preopened directories | `fd_prestat_get`, `fd_prestat_dir_name`, `path_open` | Resolve paths under the granted directory and request only the required rights. |
| Files | `fd_read`, `fd_write`, `fd_seek`, `fd_filestat_get`, `fd_close` | Preserve file offsets and partial progress. Close each owned descriptor once. |

Apply the [memory rules](backend.md#linear-memory) to every pointer, length, descriptor array and result buffer.
Build WASI records with their specified widths and alignment. Keep 64-bit file offsets and timestamps intact.
Validate counts and returned ranges before reading buffers. Map host errors to the existing FPAS error types.

## Step 3. Remove native math dependencies

Inventory every external routine in [Std.Math](../../../src/fpas/std/math.fpas).
Use WebAssembly instructions where the [FPAS numeric rules](../../pascal/std/math.md) agree.
Cover `sqrt`, `abs`, `floor`, `ceil`, `trunc` and `copysign` first.

Use pure FPAS for the remaining operations on all three targets.
Include transcendental functions, exponent scaling, remainders, `nextafter`, fused multiply-add and both gamma functions.
Preserve signed zero, subnormal values, rounding and failure behavior.
Verify each group against the [real-number tests](../../../tests/fpas/std/math/real.fpas) before enabling it.
Keep native math libraries and browser-specific math imports out of the portable runtime.

## Unsupported operations

Distinguish operations missing from a target from requests that can fail on a particular host.

- Reject unsupported operations in the shared semantic driver. Give the same diagnostic for fresh and cached `check` and `build`.
  Allow portable declarations from a unit that also offers target-specific services.
- Reject console I/O, arguments, environment queries, files, clocks and random bytes on the freestanding target.
  Keep the module free of imports. A WASI host can instead deny access to a supported file operation.
  Report that denial through `IoError`.
- Exclude child processes, OS pipes, pseudoterminals, sockets, dynamic library loading, native signals and native threads.
  Only the browser adapter can use the [CUI boundary](cui.md#share-memory-and-callbacks).
- Run independent `RunGraph` and `GenerateParallel` work serially only when the compiler can preserve [parallel semantics](../../pascal/language/concurrency/parallel.md).
  Preserve result order, failure selection and cleanup. Reject unsupported cases during semantic checks.
- Reject `Std.Execution.Tasks` scopes, blocking mailbox operations, actors and shared atomic operations until the runtime can preserve their contracts.
  Running a producer to completion can block before the receiver starts.
  The [bounded mailbox test](../../../tests/fpas/std/execution/mailboxes.fpas) sends ten values through a mailbox with two slots.
  Require progress, cancellation, timeout, deadlock and cleanup tests before enabling these operations.

Apply the [Phase 3 checks](verification.md#phase-3-managed-runtime-and-wasi) to both the import-free runtime and the WASI adapter.

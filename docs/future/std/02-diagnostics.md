# Phase 2. Diagnostics and measurement

Give a caller control over event output, trace context and repeatable measurements.
Use [phase 1](01-binary.md) for identifier bytes and Hex.
Keep the [compiler profiler](../../pascal/program-structure/cli/profiling.md) independent of library logging.

## 2.1. Std.Diagnostics.Log

1. Define an event with UTC time, severity, category, message and ordered named fields.
   Start with strings, booleans, signed and unsigned integers and finite floating-point values.
2. Define a logger with a minimum severity and an explicit destination. Pass it to the code that emits events.
   Filter before constructing expensive fields or reading the clock. Test this with a counting callback.
3. Reject duplicate field names. Keep user fields inside a separate object to protect event metadata.
   Replace fields marked sensitive before formatting. Never inspect arbitrary records for log data.
4. Provide a bounded memory destination for tests, a text destination for [stderr](../../pascal/std/io/streams.md)
   and a [JSON Lines](../../pascal/std/text/json/lines.md) destination for files.
5. Encode a complete event before writing. Serialize access through one writer per destination.
   Specify maximum event bytes, memory capacity, flush behavior and how callers observe a full destination.

Keep the writer owner alive until all producers finish. Use a scoped session for files.
Return write, flush and encoding errors directly. Avoid recursive logging when output fails.
Record a partial write as a failure. Never retry a complete event after writing a prefix.

## 2.2. Std.Diagnostics.Trace

- Define a copyable context with a 16-byte trace ID and an 8-byte span ID.
  Use fresh nonzero IDs. A child retains its trace ID and records the parent's span ID.
- Start a span with a name, optional parent and start time. Use [monotonic time](../../pascal/std/time.md) for elapsed duration.
  A change to the wall clock must leave elapsed time unchanged.
- Pass context explicitly to [tasks](../../pascal/std/execution/tasks.md). Keep ownership of an active span with one scope.
- Finish once with success, expected error or cancellation. Record an unfinished scope exit separately.
  Provide an explicit finish operation for callers that need to observe output errors.
- Attach the active IDs to log events. Format IDs at the output boundary.
  Keep network exporters and remote sampling outside the first delivery.

Test nested spans, simultaneous siblings, a child that fails and a cancelled scope.
Match starts to ends by ID. Verify that unrelated tasks never acquire each other's context.

## 2.3. Std.Diagnostics.Benchmark

1. Separate fixture setup, warmup, measured work, result verification and reporting.
   Require a consumed result or checksum for each workload.
2. Calibrate an iteration count above clock resolution. Set a maximum count and total time budget.
   Use the same count and equivalent starting data for both members of a pair.
3. Alternate baseline-first and candidate-first order. Save run order, sample index, iterations and elapsed nanoseconds.
   A failed checksum invalidates the pair. Keep the reason in the report.
4. Compute median time per operation, spread and paired ratios from valid samples.
   Label the ratio as candidate time divided by baseline time. Exclude zero denominators with a reason.
5. Export a versioned report with raw observations. Integrate with the [repository runner](../../pascal/program-structure/cli/benchmarks.md).
   Report unavailable memory counters as unavailable. Keep compiler measurements separate.

## Completion

Use fixed times and IDs to compare text and JSON output byte for byte.
Inject short writes and a failed flush. Check concurrent output for interleaved records.
Recompute a benchmark summary from saved observations and verify it against a known sample set.
Measure disabled logging, enabled logging and nested spans independently.
Apply the [shared checklist](verification.md) before [phase 3](03-formats.md).

## Phase 2 completion record

Status: complete on native Windows x86-64 and native Linux x86-64 (WSL2).

### Delivered APIs

- [Std.Diagnostics.Log](../../pascal/std/diagnostics/log.md): structured `Event`, `Severity` (`Err` because `Error` is a reserved keyword; formats as `error`/`ERROR`), duplicate-field rejection, pre-format `[REDACTED]` masking, metadata isolation inside `"fields"`, lazy severity filtering, UTC RFC 3339 timestamps, hex trace/span IDs at the output boundary, bounded memory sink, stderr text sink, scoped `FileSession` JSON Lines sink, and injectable custom sink.
- [Std.Diagnostics.Trace](../../pascal/std/diagnostics/trace.md): nonzero 16-byte `TraceId` and 8-byte `SpanId`, copyable `Context`, monotonic elapsed duration, `Outcome` (`Succeeded` because `Ok` is a reserved keyword; formats as `"ok"`), owned `ActiveSpan` with atomic finish-once semantics and `Unfinished` scope-exit reporting, memory recorder, and `LogRecorder`.
- [Std.Diagnostics.Benchmark](../../pascal/std/diagnostics/benchmark.md): `SummarizeTimings`, `Calibrate`/`CalibrateWithClock`, alternating `Compare`/`CompareWithClock`, checksum invalidation, `candidate / baseline` ratios with zero-denominator exclusion, and versioned JSON round-trip with `Recompute`.
- Repository runner integration: [benchmarks/runner/model.fpas](../../../benchmarks/runner/model.fpas) delegates `SummarizeTimings` to `Std.Diagnostics.Benchmark` and registers the `diagnostics` group ([diagnostics.fpas](../../../benchmarks/std/diagnostics/diagnostics.fpas)).

### Benchmark evidence (release, 3 iterations)

Replacing array concatenation (`Array + [Item]`) with `Std.Collections.ArrayList.Buffer` and `Std.Bytes.Buffer` in the memory sinks eliminated O(n²) growth:

| Benchmark | Windows before | Windows after | Windows natAlloc | Linux (WSL2) after | Linux natAlloc | Checksum |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `diagnostics-log-disabled` | 53.6 ms | 33.2 ms | 4 (4,032 B) | 56.7 ms | 4 (4,032 B) | `65536` |
| `diagnostics-log-enabled` | 1,132.9 ms | 585.8 ms | 6 (37,408 B) | 1,995.3 ms | 6 (37,408 B) | `755712` |
| `diagnostics-trace-spans` | 2,749.2 ms | 156.0 ms | 7 (139,808 B) | 659.2 ms | 7 (139,808 B) | `110592` |

Earlier `diagnostics-trace-spans` allocated 1,074 MB across 15,902 native allocations on Windows (15,900 on Linux); `diagnostics-log-enabled` allocated 66.5 MB across 3,613 native allocations.

### Verification summary

- Linux x86-64 (WSL2): `./build.sh` published SDK; Bootstrap C tests `8/8`; workspace check passed; `./build.sh test --all` passed `3,963/3,969` (5 benchmark timeouts passed solo with `--jobs 1`; `PublishedCompilerReproducesItself` expects a release/dist compiler rather than a dev compiler).
- Windows x86-64: `.\build.ps1` published SDK; `diagnostics-tests` `28 passed, 0 failed`; `Tests.Native.Benchmarks` `13/13` passed (`ProfilesTextCollectionsAndPipes` ran outside the sandbox for Windows named pipes).

### Remaining limits and language findings

- `Error` and `Ok` are reserved keywords in FPAS; public enums use `Severity.Err` and `Outcome.Succeeded`.
- FPAS rejects destructuring owned payloads in `case` (`FP3065`) and returning `const`/`using const` resources (`FP3066`), so `Log.OpenFile` probes writable access before opening the `FileSession` handle.
- `diagnostics-log-enabled` and `diagnostics-trace-spans` remain unmeasured on a single pinned idle core for cross-OS wall-time comparison.

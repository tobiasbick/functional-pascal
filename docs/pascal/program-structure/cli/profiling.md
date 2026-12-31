# Profiling FPAS programs

Use `fpas profile run` to measure routine timing, line hotspots, managed heap allocations,
raw/C allocations, ARC, host operations, call stacks, and cooperative tasks.
Pass a `.fpas` program source or a `.fpasproj` project of kind `"program"`.
Pass program arguments after `--`.

Use `--output FILE --dry-run` to preview the destination without launching the program.
Choose a local file outside Git metadata without links or parent traversal.
A preview does not compile the program or check its transitive inputs.

```sh
bin/fpas profile run app.fpasproj -- input.txt
bin/fpas profile run --json --limit 20 app.fpasproj -- input.txt
bin/fpas profile run --json --summary app.fpasproj -- input.txt
bin/fpas profile run --output profile.json app.fpasproj -- input.txt
bin/fpas profile run --format folded --output profile.folded app.fpasproj
bin/fpas profile run --runs 5 --warmup 1 --sort bytes --filter Parser app.fpasproj
```

`fpas profile run` builds an optimized executable by default or restores it from the `.profile` cache.
Pass `--dev` to build without whole-program optimizations.
The profiler starts the executable with `FPAS_PROFILE_OUTPUT` set.
The runtime removes that variable at startup so child processes do not overwrite the parent report.

The profiler records the caller and task threads of an [independent task scope](../../std/execution/tasks.md#independent-scopes).
The threads take turns running managed code and can still make progress while the other thread waits inside C.
The report includes that wait in wall time.

## Profile the compiler

Run `fpas profile self [INPUT]` to measure the current compiler during an uncached build.
From the repository root, omit `INPUT` to build `src/fpas/compiler/fpas.fpasproj`.
The child compiler uses a temporary output and build cache.
It inherits the SDK selection, including explicit `--std-root`, `--runtime-root` and `--runtime-cache-dir` options.
Pass `--release` to enable whole-program optimization for the child build.
Use a separate `.json` file for the report when `--format json` is selected.

```sh
bin/fpas profile self --sample
bin/fpas profile self --release --output before.json app.fpasproj
bin/fpas profile self --compare before.json --json app.fpasproj
```

The `phasesNs` object shows disjoint elapsed intervals in nanoseconds.
It separates `parsing`, `semantics`, `loweringSsa`, `optimization`, `codegen`, and `linking`.
Startup, project loading, verification, and file publication can take additional time.
The target name identifies the input. The digest identifies the compiler executable.

## Compare two reports

Use `fpas profile compare BEFORE AFTER` to compare two saved JSON reports without executing the program.
Choose an output path that differs from both input reports.
Pass `--json` to read a `fpas-profile-comparison` document.
Pass `--limit N` to bound routine and line delta rows.
Pass `--output FILE` to write the report atomically instead of printing to stdout.

Both files must contain successful reports for the same target path, target kind, and measurement mode.
When `--compare FILE` is passed to `fpas profile run` or `fpas profile self`, the CLI validates the baseline before building or running the target.
The command subtracts `BEFORE` from `AFTER`. A negative time means that the second run took less time.
The `comparison` object includes `beforeDigest`, `afterDigest`, signed summary deltas with percentage strings, `phasesNs` deltas, routine deltas, and line deltas.

## Measurement modes

The default mode tracks each call, managed allocation, raw/C allocation, and host call.
The `callGraph` array lists caller names, callee names, and call counts for observed edges.
The row limit does not truncate `callGraph`.
Check `summary.droppedEdges`, `summary.droppedRoutines`, `summary.droppedLines`, and `summary.droppedStacks` for missed entries.
Inlining and tail transfers can remove physical calls.

Use `--sample` to reduce overhead.
The runtime combines event sampling with a 10 ms OS timer sampler that interrupts even tight CPU loops with no calls or allocations.
Use line timings to locate candidate code and measure changes again without profiling.
Sample mode counts allocations on each event. Use `--sort bytes` or `--sort native-bytes` to find allocation hotspots.
The profiler attributes managed bytes to routines and source lines. It attributes native bytes to routines.
Per-row call counts are null in JSON and `-` in text.
The call graph is empty in sample mode.

## Options and streams

| Option | Behavior |
| --- | --- |
| `--sample` | Select cooperative event and 10 ms OS-timer stack sampling. |
| `--compare FILE` | Subtract a saved successful JSON profile for the same target and mode. |
| `--format FORMAT` | Choose `text`, `json`, or `folded` (root-to-leaf flamegraph stacks). |
| `--sort KEY` | Sort routine rows by `self`, `inclusive`, `allocations`, `bytes`, `native-bytes`, `settles`, `calls`, or `host`. |
| `--filter TEXT` | Keep only routines and lines matching `TEXT` (ASCII case-insensitive). |
| `--min-percent N` | Exclude rows below `N` percent of active time (`0` through `100`). |
| `--runs N` | Execute up to `N` measured runs (`1` through `20`). Report the first failure or the upper middle run by wall time. |
| `--warmup N` | Execute `N` unmeasured warmup runs (`0` through `5`) before measurement. |
| `--dev` | On `fpas profile run`, build without whole-program optimizations. |
| `--release` | On `fpas profile self`, pass `--release` to the child build. |
| `--json` | Write the profile report as JSON to stdout. |
| `--output FILE` | Write the report atomically to `FILE` (JSON by default unless `--format` is set) and relay the program's stdout and stderr unchanged. |
| `--limit N` | Bound `routines.rows`, `lines.rows`, `stacks`, and comparison delta rows to `N` entries (`1` through `200`, default `20`). |
| `--summary` | In JSON mode, omit `callGraph` and `stacks`, and return empty `routines.rows` and `lines.rows` with `limit: 0`. |
| `--timeout-ms MS` | Limit execution time per run in milliseconds (`120000` for programs and `600000` for compiler builds by default). Use `0` to disable. |

The [timing summary](../../std/diagnostics/benchmark.md) includes the median and median absolute deviation (MAD) of measured wall times.
The profiler excludes warm-up runs. For an even count, it selects the upper middle run for the detailed report.
Runs with equal wall times retain their execution order.

Choose `--json` or `--output FILE`. If you supply both, `fpas profile run` returns a usage error before running the program.
Do not combine `--json` with `--format text` or `--format folded`.
Choose an output path that differs from every compilation input.
Without `--output`, the profiler discards the program's stdout and stderr.
In file mode, progress events and program stderr share stderr if you enable progress.

The default exit status forwards the profiled program's exit status.
Usage errors return `2`, compilation failures return `1`, and timeouts return `124`.
A failing program that finishes through normal runtime cleanup still produces a profile report with `status: "error"`.
On `--timeout-ms`, the profiler requests an atomic snapshot from the runtime's background watcher before stopping the child, so timed-out runs still report captured routines, lines, stacks, and counters with `status: "timeout"`.
Uncatchable signals (for example `SIGKILL`) stop the process before the runtime can write a report.

## JSON report schema

`--json` and `--output FILE` (with JSON format) emit one UTF-8 JSON document (`version: 1`, `format: "fpas-profile"`).
Target and source paths are absolute, including paths to the standard library and sources outside the working directory.
The report omits program arguments, environment variables, and program values.

| Field | Meaning |
| --- | --- |
| `version`, `format` | `1` and `"fpas-profile"` |
| `status`, `exitCode`, `signal`, `message` | `"ok"`, `"error"`, or `"timeout"`, plus the process outcome |
| `target` | `kind` (`"source"`, `"project"`, or `"compiler"`), display `name`, and executable `digest` |
| `summary` | Wall, active, ARC, and host times (ms and ns), call and allocation counts, peak heap, RSS, native totals, ARC counters, sampling counters, and dropped counts |
| `counters` | Detailed runtime totals, including `liveHeapBytes`, `liveNativeBytes`, `peakNativeBytes`, `nativeFrees`, `arcPublished`, `arcReleased`, `hostCalls`, `taskSpawns`, and `taskYields` |
| `runs` | Present when `--runs > 1`: `{ "count", "warmup", "medianNs", "madNs", "wallNs": [...] }` |
| `phasesNs` | Present on `profile self`: `{ "parsing", "semantics", "loweringSsa", "optimization", "codegen", "linking" }` |
| `delta` | Present with `--compare`: signed differences for `wallNs`, `allocatedBytes`, `peakHeapBytes`, `peakResidentBytes`, `nativeAllocatedBytes`, and `arcNs` |
| `comparison` | Present with `--compare`: `beforeDigest`, `afterDigest`, `summary`, optional `phasesNs`, `routines`, and `lines` deltas with percentage strings |
| `hostCategories` | Calls and nanoseconds grouped by `fs`, `console`, `process`, `network`, `pipe`, and `other` |
| `callGraph` | Array of `{ "caller", "callee", "calls" }` edges |
| `stacks` | Top `N` root-to-leaf stacks `{ "frames", "selfNs", "samples", "truncated" }` |
| `routines` | `{ "total", "limit", "rows" }` with `name`, `file`, `line`, `calls`, `selfNs`, `selfMs`, `inclusiveNs`, `inclusiveMs`, `selfPercent`, `inclusivePercent`, `hostCalls`, `hostNs`, `hostMs`, `arcSettles`, `arcSettleNs`, `allocations`, `allocatedBytes`, `nativeAllocations`, `nativeAllocatedBytes`, `samples`, and `topCaller` |
| `lines` | `{ "total", "limit", "rows" }` with `file`, `line`, `routine`, `selfNs`, `selfMs`, `selfPercent`, `arcSettles`, `arcSettleNs`, `allocations`, `allocatedBytes`, and `samples` |
| `findings` | Up to twelve structured observations derived from counters and hotspots |

Time categories `activeNs`, `arcNs`, and `hostNs` are disjoint.
Use `--sort settles` to rank routines and lines by time in local ARC transfers.
`arcSettles` counts these transfers and `arcSettleNs` gives their duration in nanoseconds.
The duration is part of `arcNs`. `activeNs` excludes ARC pauses and synchronous host slices.
The comparison uses exact nanoseconds when available. It converts fractional milliseconds to nanoseconds once.
Native allocation totals exclude direct allocations inside external libraries.
Managed and native totals can overlap. Do not add them to estimate resident memory.

The [command options](../../../../src/fpas/compiler/compiler/cli/run/profile/options.fpas),
[report files](../../../../src/fpas/compiler/compiler/cli/run/profile/files.fpas), and
[phase hook](../../../../src/fpas/compiler/compiler/source/phases.fpas) support both commands.

## Findings

Each finding contains a stable `code`, a short `message`, an `evidence` list (`name`, `value`, `unit`, and optional `denominator`), an optional `location` (`routine`, `file`, `line`), and `nextSteps`.

| Code | Condition |
| --- | --- |
| `high_arc_time` | ARC commits or settles take at least 10% of `wallMs`. |
| `high_arc_settle_time` | At least 10 local transfers take at least 50% of `arcMs`. |
| `allocation_hotspot` | In exact mode, one routine allocates at least 50% of `allocatedBytes` (at least 100 allocations and 64 KiB total). |
| `native_allocation_hotspot` | In exact mode, one routine allocates at least 50% of `nativeAllocatedBytes` (at least 64 KiB total). |
| `high_host_time` | Host I/O and process operations take at least 30% of `wallMs`. |
| `excessive_yields` | Cooperative task yields exceed spawned tasks by more than 100 times. |
| `dominant_routine` | The slowest routine accounts for at least 50% of `activeMs` (works in exact and sample modes). |
| `call_hotspot` | In exact mode, a routine runs at least 10000 calls and takes at least 20% of `activeMs`. |
| `hot_line` | One source line accounts for at least 40% of `activeMs`. |
| `dropped_profile_data` | At least one table dropped an edge, routine, line, or stack entry. |
| `live_heap_at_exit` | Managed heap bytes remained live after shutdown cleanup. |
| `live_native_at_exit` | Tracked raw/C bytes remained live at exit. |

## Agent workflow

1. Run `fpas profile run --json INPUT -- ARGS` (or `--output FILE` when program stdout is needed).
2. Read `findings`, then inspect the leading rows of `routines`, `lines`, and `hostCategories`.
3. Use `--format folded` when you need full call paths for flamegraph inspection.
4. Change the hotspot, rerun the same workload with `--compare before.json`, and inspect `comparison.routines` and `comparison.lines`.

Try `bin/fpas profile run --json tests/native/profile/profile_fixture.fpas -- ok` from the repository root.
See the [fixture](../../../../tests/native/profile/profile_fixture.fpas) and the [native profiler](../compiler/native-profiling.md) for measurement and attribution.
See the [CLI guide](cli.md) for build commands and progress options.

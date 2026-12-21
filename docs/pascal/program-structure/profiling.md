# Profiling FPAS programs

Use `fpas profile` to measure routine timing, line hotspots, managed heap allocations,
ARC, host operations, and cooperative tasks in one command. Pass a `.fpas`
program source or a `.fpasproj` project of kind `"program"`. Pass program arguments after `--`.

Use `--output FILE --dry-run` to preview the destination without launching the program.
Choose a local file outside Git metadata without links or parent traversal.
A preview does not compile the program or check its transitive inputs.

```sh
bin/fpas profile app.fpasproj -- input.txt
bin/fpas profile --json --top 20 app.fpasproj -- input.txt
bin/fpas profile --output profile.json app.fpasproj -- input.txt
```

`fpas profile` builds an optimized executable or restores it from the `.profile` cache.
The profiler starts the executable with `FPAS_PROFILE_OUTPUT` set. The runtime unsets that variable
at startup so child processes do not overwrite the parent report.

The profiler records the caller and task threads of an [independent task scope](../std/execution/tasks.md#independent-scopes).
The threads take turns running managed code and can still make progress while
the other thread waits inside C. The report includes that wait in wall time.

## Profile the compiler

Run `fpas profile-self [INPUT]` to measure the current compiler during an uncached development build.
From the repository root, omit INPUT to build `src/fpas/compiler/fpas.fpasproj`.
The child compiler uses its installed SDK and a temporary output and cache directory.
Use a separate `.json` file for the report.

```sh
bin/fpas profile-self --sample
bin/fpas profile-self --output before.json app.fpasproj
bin/fpas profile-self --compare before.json --json app.fpasproj
```

The `phasesNs` object shows disjoint elapsed intervals in nanoseconds.
It separates parsing and directives, semantic analysis, lowering to SSA, optimization, code generation and linking.
Startup, project loading, verification and file publication can take additional time.
The target name identifies the input. The digest identifies the compiler executable.

## Compare two reports

Use `fpas profile-compare BEFORE AFTER` to compare two saved reports without executing the program.
Pass `--json` to read the `delta` fields from a `fpas-profile-comparison` document.
Both files must contain successful reports for the same target path, target kind and measurement mode.
The command subtracts BEFORE from AFTER. A negative time means that the second run took less time.

## Measurement modes

The default mode tracks each call and managed allocation.
The `callGraph` array lists caller names, callee names and call counts for observed edges.
The row limit does not truncate this array. Check `summary.droppedEdges` for missed calls.
Inlining and tail transfers can remove physical calls.

Use `--sample` to reduce overhead. The runtime samples stacks at selected events.
A loop without calls or allocations can run between samples.
Use line timings to locate candidate code and measure changes again without profiling.
Sample mode preserves process totals. Per-row call and allocation counts are null.
The call graph is empty in this mode.

## Options and streams

| Option | Behavior |
| --- | --- |
| `--sample` | Select cooperative stack sampling. |
| `--compare FILE` | Subtract a saved successful JSON profile for the same target and mode. |
| `--json` | Write the profile report as JSON to stdout. |
| `--output FILE` | Write the JSON report atomically to `FILE` and relay the program's stdout and stderr unchanged. |
| `--top N` | Bound `routines.rows` and `lines.rows` to `N` entries (1 through 200, default 20). |
| `--timeout-ms MS` | Limit execution time in milliseconds (120000 for programs and 600000 for compiler builds by default). Use `0` to disable. |

Choose `--json` or `--output FILE`. If you supply both, `fpas profile`
returns a usage error before running the program. Choose an output path that
differs from every compilation input. Without `--output`, the profiler discards
the program's stdout and stderr. In file mode, progress events and program
stderr share stderr if you enable progress.

The default exit status forwards the profiled program's exit status. Usage errors return `2`,
compilation failures return `1`, and timeouts return `124`. A failing program still produces a
profile report with `status: "error"`.

## JSON report schema

`--json` and `--output FILE` emit one UTF-8 JSON document (`version: 1`,
`format: "fpas-profile"`). Target and source paths are absolute, including paths
to the standard library and sources outside the working directory.
The report omits program arguments, environment variables, and program values.

| Field | Meaning |
| --- | --- |
| `version`, `format` | `1` and `"fpas-profile"` |
| `status`, `exitCode`, `signal`, `message` | `"ok"`, `"error"`, or `"timeout"`, plus the process outcome |
| `target` | `kind` (`"source"` or `"project"`), display `name`, and executable `digest` |
| `summary` | `wallMs`, `activeMs`, `arcMs`, `hostMs`, `calls`, `allocations`, `allocatedBytes`, `peakHeapBytes`, `arcCommits` |
| `counters` | Detailed runtime totals, including `liveHeapBytes`, `arcPublished`, `arcReleased`, `hostCalls`, `taskSpawns`, and `taskYields` |
| `routines` | `{ "total", "limit", "rows" }` ranked by `selfMs`, with `name`, `file`, `line`, `calls`, `selfMs`, `inclusiveMs`, `selfPercent`, `inclusivePercent`, `hostMs`, `allocations`, `allocatedBytes`, and `topCaller` |
| `lines` | `{ "total", "limit", "rows" }` ranked by `selfMs`, with `file`, `line`, `routine`, `selfMs`, `selfPercent`, `allocations`, and `allocatedBytes` |
| `findings` | Up to eight structured observations derived from counters and hotspots |

The summary also contains `wallNs`, `arcNs`, `sampling` (0 or 1), `samples` and the following metrics.

| Field | Meaning |
| --- | --- |
| `arcCommits` | Shared count transfers |
| `arcRecovered` | Updates that regained exclusive access |
| `arcReused` | Constructors that reused an existing allocation |
| `arcSettles`, `arcSettleNs` | Local transfers and their share of `arcNs` in nanoseconds |
| `peakResidentBytes` | Peak resident process memory before report generation, including profiling overhead. Zero indicates an unavailable counter. |
| `nativeAllocations`, `nativeAllocatedBytes` | Successful requests through the default raw and C allocators, including runtime storage |
| `heapBeforeCleanupBytes` | Managed heap usage before the last ARC commit |
| `droppedEdges` | Calls that the graph could not record |

Native allocation totals exclude direct allocations inside external libraries.
Managed and native totals can overlap. Do not add them to estimate resident memory.
The optional `delta` object contains signed changes in wall time, ARC time, managed and native allocation bytes, peak heap and peak resident memory.
Use the same arguments and workload for both measurements.

The [command options](../../../src/fpas/compiler/compiler/cli/run/profileoptions.fpas),
[report files](../../../src/fpas/compiler/compiler/cli/run/profilefiles.fpas) and
[phase hook](../../../src/fpas/compiler/compiler/source/phases.fpas) support both commands.

## Findings

Each finding contains a stable `code`, a short `message`, an `evidence` list (`name`, `value`,
`unit`, and optional `denominator`), an optional `location` (`routine`, `file`, `line`), and
`nextSteps`.

| Code | Condition |
| --- | --- |
| `high_arc_time` | ARC takes at least 10% of `wallMs`. |
| `allocation_hotspot` | One routine allocates at least 50% of `allocatedBytes` (at least 100 allocations and 64 KiB total). |
| `high_host_time` | Host I/O and process operations take at least 30% of `wallMs`. |
| `excessive_yields` | Cooperative task yields exceed spawned tasks by more than 100 times. |
| `dominant_routine` | The slowest called routine accounts for at least 50% of `activeMs`. |
| `call_hotspot` | A routine runs at least 10000 calls and takes at least 20% of `activeMs`. |
| `hot_line` | One source line accounts for at least 40% of `activeMs`. |

## Agent workflow

1. Run `fpas profile --json INPUT -- ARGS` (or `--output FILE` when program stdout is needed).
2. Read `findings`, then inspect the leading rows of `routines` and `lines`.
3. Change the hotspot, rerun the same workload, and compare `target.digest`, `summary`, and `counters`.

Try `bin/fpas profile --json tests/native/profile/profile_fixture.fpas -- ok`
from the repository root. See the [fixture](../../../tests/native/profile/profile_fixture.fpas)
and the [native profiler](native-profiling.md) for measurement and attribution.

See the [CLI guide](cli.md) for build commands and progress options.

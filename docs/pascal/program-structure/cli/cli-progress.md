# Compiler progress

At a terminal, commands that compile or analyze sources name the phase in
progress. `Read` starts when the compiler reads a source file. `Check` or
`Reuse` names one unit. `Flow` follows the last unit. A build then shows
`Lower`, `Finish`, and `Code` before `Built` or `Reused`. When a phase
continues for two seconds, the same line repeats with the elapsed time.
`Code` stays in place until the native emitter returns.

Progress identifies each source file by its absolute path in text and JSON Lines.
On a result cache hit, `Reuse` lists the validated inputs. `fmt` emits one progress
row per selected source when progress is enabled. The counter and path occupy
separate fields even for large workspaces.

During native code generation, `native.routine` reports an emitted routine.
`native.routine.ssa.borrow` identifies a caller whose local exclusive borrow passed SSA verification.
`native.routine.runtime` identifies a selected SDK runtime routine.
`native.routine.reused` reports a routine linked from the runtime archive or a [unit object](../build/unit-objects.md).
The object can come from the SDK, a previous build or the current build.
`native.global` reports each retained global binding in initialization order.
`native.import` reports a symbol in the loader import table. These JSON Lines
events give the symbol name in `name`. Reusing an executable skips code generation.

`lint` names `Scan`, `Layout`, `Cycles`, and `Graph`. `test` reports the
compiler phases, then the case on each worker. `debug` and `profile` show
`Code`, then `Run` until the program stops. `cache show` and `cache clear`
name each cache directory. `debug` also shows the file, line number, and
source text at a stop. Use `fpas --help` for the command list and
`fpas COMMAND --help` for aligned argument and option descriptions.

| Global option | Stream behavior |
| --- | --- |
| `--progress=auto` (default) | Show text progress on an interactive stderr. For redirected workspace checks, builds, and tests, show a compact summary. Keep auto progress quiet for JSON reports and test catalogs. |
| `--progress=text` | Write progress rows to stderr, including when redirected. Redirected rows contain plain text. |
| `--progress=jsonl` | Write one UTF-8 JSON object per progress event on stderr. Select the stdout format with [`--json`](cli.md#structured-output). |
| `--progress=off` | Suppress progress. The selected command still produces its normal result and diagnostics. |

```sh
fpas build --json --progress=jsonl app.fpasproj >build.json 2>progress.jsonl
fpas --progress=jsonl test --json --jobs 4 fpas.workspace >tests.json 2>events.jsonl
```

Set `NO_COLOR` for plain rows without color or cursor movement. The build summary
shows the number of built and reused executables and the elapsed time.

The compact workspace summary starts with the workspace path. During compiler
work, it emits a `Working` line at progress intervals. Project lines include
the position, total, and absolute manifest path. Checks report project outcomes.
Builds and tests report each project as its work starts. Use `--progress=text`
for the full list of source and test case events.

During test execution, the compact summary writes a `Testing` line to stderr every five seconds.
It shows completed and selected tests for the current project, pass and failure counts,
the number of running tests, and elapsed minutes and seconds.
Each test that has run for at least five seconds appears below the line with its name and elapsed time.
The counters start again for each project.

Read both streams while the command runs. Every progress event contains
`version` (1), `command` and `event`. Each event ends with `atMs`, the
milliseconds since the command started. The difference between the `atMs`
values of two consecutive phases is the duration of the first phase.
`file.started` includes `file` and `phase` (`read` for source loading,
`format` for formatting). `target.emitting`
uses the `code` phase. `phase.started` names the phase in `phase`. It includes
`file`, `index`, and `total` when the phase has them. `phase.heartbeat`
repeats that phase with `elapsedMs` after two seconds. A cached executable
produces `target.reused`. A test start identifies the case and worker. A
debugger stop includes the source text when the file is readable. Use the
process exit status for the final outcome.
Workspace project events include `file`, `index`, and `total`.

See the [CLI guide](cli.md), the [progress implementation](../../../../src/fpas/compiler/compiler/cli/shared/progress.fpas), and [progress tests](../../../../tests/native/toolchain/cliprogress.fpas).

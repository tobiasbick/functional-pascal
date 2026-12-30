# Testing FPAS projects

<!-- repository-only -->
Run the repository suite from the root with `bin/fpas test fpas.workspace`.
Register each new test project in that workspace. The [bootstrap guide](../build/bootstrap.md)
describes the C11 support tests and the [Stage 1 conformance suite](../build/bootstrap-source.md#tests).
<!-- /repository-only -->

Use `fpas init tests Checks` to create a test project and one annotated unit.
Run `fpas test Checks/Checks.fpasproj`. Expect `PASS Checks.Example`.
Replace the example assertion with a check for your own code.

## Create a test project

```text
my-app/
  tests/
    math-tests.fpasproj
    math.fpas
```

Save this project as `tests/math-tests.fpasproj`.
`root` resolves to `my-app/` because the manifest is in `tests/`.
The namespace `Tests` selects `tests.fpas` if present and all units under `tests/`.
FPAS maps `Tests.Math` to `tests/math.fpas` under the source root.
FPAS discovers annotated tests in the selected units. Omit `entry` and `entries`.
The manifest does not accept `sources`, `files`, or `include`.
When a test uses a production unit, add the unit's project to `references`.

```json
{
  "version": 1,
  "name": "math-tests",
  "kind": "tests",
  "root": "..",
  "namespaces": ["Tests"]
}
```

Save the following unit as `tests/math.fpas`.
[`Std.Test`](../../std/test.md) declares facts and theories.
[`Std.Test.Assert`](../../std/test/assert.md) checks the result.

```pascal test
unit Tests.Math;

uses Std.Test as Test;
uses Std.Test.Assert as Assert;

@Test.Fact('Zero is neutral')
procedure ZeroIsNeutral();
begin
  Assert.Equal(7, 7 + 0);
end procedure;

end unit;

```

## Running tests

From `my-app/`, list the tests and run them. The single test must pass.

```sh
fpas test --list tests/math-tests.fpasproj
fpas test tests/math-tests.fpasproj
```

Use [test --affected](affected-tests.md) to select tests by changed paths or a saved edit plan.

```sh
fpas test --list --filter Zero tests/math-tests.fpasproj
fpas test --json --timeout-ms 5000 tests/math-tests.fpasproj
fpas test --jobs 1 --json tests/math-tests.fpasproj
fpas test --fail-fast tests/math-tests.fpasproj
```

## Test processes and working directories

The compiler builds one native executable per annotated test project. The runner asks
`Std.Test` for its catalog in a separate process and launches each selected case
in a fresh process in the project's directory. It continues after a failure.
Its temporary build directory is scoped to the run. The default limit is
30 seconds per case for a project and ten minutes per case for a workspace.
Use `--timeout-ms` to change the limit. A case with
[`@Test.TimeLimit`](../../std/test.md) gets the larger of the two limits.
Each case has a combined output limit of 64 KiB.
`--list` shows the selected cases. `--filter` matches a substring of the
qualified routine name, display name, or theory row, ignoring ASCII case.

Pass a `.workspace` to run all its test projects in manifest order.
Use `--project NAME` to select one test project by its manifest name.
The selection has its own failure history and test catalog cursors.
See [workspace project selection](../projects/projects.md#selecting-one-workspace-project).
Each test runs in its own project's directory. Filtering and listing cover the
whole workspace. Workspace JSON rows include the project path in `project`.
Parallel jobs run within one project at a time.
The runner uses [bounded tasks](../../std/execution/tasks.md) to start and wait for native test processes.
Each case runs in a separate process. The runner keeps its queue and results in memory.

The default `--jobs auto` uses one fewer worker than the logical CPU count,
with a minimum of one and a maximum of four. FPAS reads the allowed CPU list
on Linux and the processor count on Windows. It uses one worker if the count
is unavailable.
Use `--jobs N` (1–256) to set the limit or `--jobs 1` for tests that share
files or other resources. Each case has its own timeout and output limit.
Reports use the order shown by `--list`.

With `--fail-fast`, the first failure or timeout stops workers from starting
new cases and stops the workspace before the next test project. Cases already
started finish and appear in the report. Unstarted cases are omitted.

Use [`Std.Test.Terminal`](terminal-testing.md) in a test unit to drive an interactive executable.

The test manifest sets the case's working directory. `root` only controls source discovery.
For `tests/tests.fpasproj`, a relative file name such as `input.txt` refers to `tests/input.txt`.
The directory where you invoked `fpas test` and the build cache do not change this rule.
The `outputDir` field selects where `fpas build` writes test binaries. The runner uses a temporary directory for its own binaries.
Build the child executable first. For an executable beside the `tests/` directory, use `../app.exe` in `Terminal.Start`.

## Diagnose a failed assertion

1. Reproduce one failure with `fpas test --filter Zero tests/math-tests.fpasproj`.
2. Read the assertion line, expected value, and actual value. `Assert.Equal` takes the expected value first.
3. Check preconditions before calling the operation. For a rename, first check the original name and the selected ID.
4. Check the returned state before checking the rendered text. A stale caption can hide a correct update.
5. If the state is wrong, compare the inputs and expected value with the rule. Test a boundary and a normal value.
6. Correct the fixture, expectation, or implementation that contradicts the rule. Rerun the full project.

Use fixed times and explicit messages in logic tests. Avoid waiting for a real clock.
Use `fpas doc projects` for a shared library, `fpas doc gui-testing` for a desktop frame, and `fpas doc tui` for headless input.

## Rerun failures

```sh
fpas test --rerun-failed --list tests/math-tests.fpasproj
fpas test --rerun-failed --filter Zero tests/math-tests.fpasproj
```

A completed run that executes at least one case saves its failures in the
local cache for the selected project or workspace. Use the same input and cache
directory to rerun them. A filter narrows the saved selection. FPAS skips test
builds for projects without saved failures. Use `--no-build` when each selected
project has a saved build that still matches its inputs.

A run with all cases passing clears its failure list. If the saved failures
no longer match any cases, `--rerun-failed` succeeds with zero cases. Missing
history exits with status `2`. Listing cases and debugging leave the saved
failures in place.

## Debug one test case

```sh
fpas test --debug --filter Zero tests/math-tests.fpasproj --command locals
fpas test --debug --filter 'Zero is neutral' tests/math-tests.fpasproj --commands -
```

The filter must select exactly one case across the input. Use `--list` to
find a case or theory row name. FPAS builds the selected test with debugger
instrumentation and runs it in its project directory with its theory row
arguments. Omit `--release` when you use `--debug`.
`--debug` requires a build and runs the case within its effective
time limit. It uses the same commands and JSON Lines events as
[`fpas debug`](debugging.md).

## Paging the test catalog

```sh
fpas test --list --json --limit 25 tests/math-tests.fpasproj
fpas test --list --json --limit 25 --cursor '<nextCursor>' tests/math-tests.fpasproj
```

The `tests` array contains one page. Read the
[shared paging fields](source-queries.md#paging-result-lists) and keep the same project
and filter when passing the opaque `nextCursor` back. Keep an earlier page
only while its `snapshotId` matches. Source changes and changes to the
discovered catalog return `stale_cursor`. For an annotated suite, you can
use `--no-build` on the next page if the first page saved a build.

Use `--limit` and `--cursor` with a JSON catalog. Select it with
`--list --json`. A text listing prints
all matching names. A test execution reports every selected case.

### Repeat a test without building

Run both commands from `my-app/`. The second command reuses the saved build.

```sh
fpas test --filter Zero tests/math-tests.fpasproj
fpas test --no-build --list --filter Zero tests/math-tests.fpasproj
```

`fpas test PROJECT` saves the compiled executables as soon
as the build and discovery succeed. The saved build stays usable after a test
failure or timeout. For annotated tests, `fpas test --list PROJECT` also
prepares the cache. Listing standalone entries checks their sources. A paged
listing also checks the runtime sources so the cursor can continue from a
saved build. Run the standalone entries once to save their executables.

By default, `test` reuses a saved build when its inputs and optimization mode match.
If you specify `--no-build` alone, FPAS accepts either saved mode.
Add `--release` to require an optimized build or `--release=false` to require a development build.

`--no-build` compares content digests for the project files, loaded sources, and compiler.
The sources include imported standard units and the SDK runtime. The runner
also checks the selected standard library and runtime paths.
It restores the saved executables for discovery and execution. A missing,
changed or unreadable build exits with status `1` and diagnostic `FP1301`.
A continuation also returns `stale_cursor`. In JSON, read `diagnostics` for
`FP1301`. Omit both `--no-build` and `--cursor` to refresh the build and
start a new listing.

The selected [cache directory](../projects/projects.md#cache-directory) holds one saved build per test project.
When a test needs a fresh executable, FPAS links it against the same [runtime archive](../build/runtime-archive.md) as an application.
The [test cache](../../../../src/fpas/compiler/compiler/output/cache/testbuild.fpas) stores the executable images, input paths, and their digests.
Delete the cache and run the tests again to regenerate it.
The runner saves builds up to 64 MiB. Tests still run if the cache write fails.

### Reading results

Before the cases run, the command reports the compiler phases from
[compiler progress guide](cli-progress.md) on stderr. With text progress,
`RUN` identifies each case and its worker before the case finishes.
`PASS`, `FAIL` or `TIMEOUT` follows when the result is available, with its duration
and the number of completed cases in that project. A terminal with cursor control
also shows up to four active workers with elapsed times. Use `--progress=text`
for an append-only log on stderr. In text report mode, test catalogs and the
final summary go to stdout. With progress off, passing cases also go to
stdout. Failures and their details go to stderr.

For a failed assertion, the runner prints the test name, then the absolute
call site, message and available source line. A failed comparison shows the
expected and actual values below the source line.
The text report aligns each continuation line with the first line of the value.
For example, a comparison of two strings can produce this output.

```text
  Expected  "first
            second"
  Actual    "first
            third"
```

Use `fpas test --verbose PROJECT` to include the FPAS stack trace.
Other runtime failures show their diagnostic and first mapped location by default.
The runner includes the failed test's own stdout and stderr in both modes.

For an agent, use `--progress=jsonl`. Stderr receives `tests.selected`,
`test.started`, `test.finished` and `tests.finished` during execution.
A selection event includes the effective `workers` count.
A case event identifies its project, test, one-based index, total and worker.
Annotated cases include their declaration in `file` and `line`. A standalone
entry can have an empty `file` and line `0`.
A finish event adds the status and duration in milliseconds.
Failures include the captured output. Parallel completions can arrive in any
order. The JSON report on stdout retains discovery order.
`--json` writes a versioned report on stdout. Each executed case includes
its name, status and duration along with available diagnostic details and the
test process's captured `stdout` and `stderr`. Source locations come from discovery.
On timeout, the runner stops the process tree and reports `timeout`.

A failed assertion adds an `assertion` object to the JSON result and the
`test.finished` progress event. It contains the message, the mapped call site
(`file` and `line`) and the compiled source line when available (`source`).
For comparisons, `expected` and `actual` are display strings.
JSON escapes line endings without adding the indentation from the text report. The top-level
case location still identifies the test declaration.

With `--verbose`, the captured `stderr` field also includes the runtime stack trace
in JSON reports and progress events. See [Runtime diagnostics](../compiler/native-compiler.md#runtime-diagnostics).

Exit status `0` means all selected tests passed or the command produced the list.
A run with `--rerun-failed` or `--affected` can also succeed with an empty selection.
Status `1` means a compilation error, a failed test or an empty selection in an ordinary run.
Status `2` means invalid arguments, an
incompatible project kind or missing failure history.

<!-- repository-only -->
See the [CLI workflow tests](../../../../tests/fpas/compiler/conformance/testing/workflow.fpas)
for fail-fast, reruns, default workers and debugging.

The [native test project](../../../../tests/native/native-tests.fpasproj) uses a [fixture for private standard units](../../../../tests/native/fixtures/stdunits.fpas).
The fixture checks that the installed SDK rejects private imports with `FP3002`.
It then exports the selected units in a temporary copy of the library and builds the test program against that copy.
<!-- /repository-only -->

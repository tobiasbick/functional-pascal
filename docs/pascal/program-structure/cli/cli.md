# CLI and diagnostics

## Compiler invocation

With an [extracted SDK](../build/distribution.md#release-archives) on your `PATH`, run `fpas`.
In a source checkout, run `bin/fpas` on Linux or WSL and `.\bin\fpas.exe` in Windows PowerShell.
The examples below use Linux paths in a source checkout.

```sh
bin/fpas build source.fpas ./program
bin/fpas build --json source.fpas ./program
bin/fpas build app.fpasproj
bin/fpas build --json fpas.workspace build
bin/fpas check source.fpas
```

A program build produces a native executable. A source build requires an output path.
For an [FPASM unit](../compiler/fpasm.md), check the `.fpasm` file and build the program that imports it.
Run `fpas doc Std.Execution.Atomics` for shared cells or `fpas doc Runtime.Memory.AtomicLoadU64` for [raw atomic access](../compiler/atomics.md#raw-memory).
Run `fpas doc fpasm` for a caller and a checked search with [CPU variants](../compiler/fpasm.md#cpu-variants).
Use `fpas doc Std.Bytes.Scan.UntilEither --json` to list the supported sets for a standard routine.
By default, `build`, `run` and `test` use development mode and can reuse [unit objects](../build/unit-objects.md).
Pass `--release` to enable whole-program optimization. Use this mode to measure program performance.
For a single program source, `--exe` makes the default executable output explicit.
Use `--target TARGET` to require the target shown by `fpas env`.
The SDK accepts only its own target, `linux-x86_64` or `windows-x86_64`.
Both options require a program source. Use at most one of them.

Project and workspace builds use their manifest output paths by default.
To override them, pass a filename for a program project or a directory for a test project or workspace.
Building a `units` project checks its sources and produces no executable.
Use `--` before a path that starts with a hyphen.
See [Projects and workspaces](../projects/projects.md).

A repeated build reuses an executable when its build mode, source inputs, toolchain and
output match the saved build. When inputs change, FPAS builds the affected
target and replaces its executable only after native compilation succeeds.
Workspace source checks complete before FPAS publishes any executable.
Each executable publishes independently.

FPAS stores build records in the [cache directory](../projects/projects.md#cache-directory).
You can delete this directory and rebuild with existing executables in place.
FPAS verifies the owner and contents of an existing executable before replacing it.
Choose a different output path if the existing file was modified or belongs to another build.

`--json` adds a `targets` array to the successful diagnostic report.
Each executable target has a `path` and a `status` of `built` or `reused`.
On failure, the JSON report contains the diagnostics and the exit status is
nonzero.

## Command help

```sh
fpas --help
fpas test --help
fpas cache show --help
```

Run `fpas` or `fpas --help` to read the agent instructions before the command list.
Read `fpas doc language` before writing FPAS code. Use `fpas doc --topics` for the other installed guides.
Use `fpas --help` to list commands and global options such as `--json`,
`--progress`, SDK roots, and cache settings. Subcommand help lists local
arguments, options, and examples, and refers to the root help for global
options. You can pass global options before or after a subcommand.

With `--help --json`, root help returns `globalOptions` and top-level command
summaries. Subcommand help returns only the selected command (and direct
`subcommands` for parent commands), with no `globalOptions` or unrelated
commands. Run `fpas schema --summary --json` for a compact index, `fpas schema COMMAND --json`
for one command group, or `fpas schema --json` for the complete catalog.
Each catalog includes `exitCodes` and per-command `defaultFormat`.
Full schema output marks internal toolchain commands with `"internal":true`.
Summary output omits internal commands.
Text help, diffs, and status messages use ANSI color when stdout supports it
and `NO_COLOR` is unset. Redirected output contains no color codes.

See the [command help tests](../../../../tests/fpas/compiler/conformance/cli/help.fpas).

## Correct a command

Invalid arguments give exit status 2. Text diagnostics go to stderr.
FPAS uses color when stderr supports it. Set `NO_COLOR` to disable color.
Redirected diagnostics contain no color codes.

| Code | Meaning | Next step |
| --- | --- | --- |
| `CLI001` | Unknown command or subcommand | Check the suggested command and its help. |
| `CLI002` | Missing input, option or value | Supply the missing argument. |
| `CLI003` | Unknown option | Check the suggested spelling for this command. |
| `CLI004` | Other invalid arguments | Check the values, combinations and extra arguments. |

For example, `fpas do` suggests `doc` and shows `fpas doc --topics`.
If you omit the input to `fpas test`, FPAS looks for workspaces and test projects
in the current directory. It does not start a test or change any files.

With `--json`, read the diagnostic on stdout. Check `diagnostics[].message` for the reason.
The command parser reports code `FP0001` and phase `usage`. Read `usageCode` for the category and `commandPath`
for the selected command. The parser report includes `usage`, `help`, spelling
`suggestions`, candidate `commands`, local `inputs` and `examples` from command help.
Some commands validate values after parsing. For example, an invalid project name in `init` gives `FP0001` without `usageCode`.
Check the proposed command before you run it. An example can use sample paths.

## Running a program

Use `fpas run [OPTIONS] INPUT [-- ARG...]` to build and start a `.fpas`
program or a `.fpasproj` with `"kind": "program"`. Select a program project
from a workspace by its `.fpasproj` path. Pass `--` before program arguments.

```sh
bin/fpas run hello.fpas
bin/fpas run app.fpasproj -- 'two words' --verbose
```

The program inherits the caller's working directory and, in text mode, standard streams.
Use `--stdin-mode=null` to supply EOF. The default is `--stdin-mode=inherit`.
`--timeout-ms N` stops the child process tree after N milliseconds of execution
and returns 124. Compilation time is excluded. Zero disables the timeout by default.
`fpas run` returns the program's exit code from 0 to 255. On Linux, a signal
exit uses 128 plus the signal number. Build errors use the compiler
diagnostics and prevent the program from starting. A runtime failure writes
its stack trace to stderr. See [runtime diagnostics](../compiler/native-compiler.md#runtime-diagnostics).

FPAS adds the directory containing the compiler to the child's library
search path. This makes SDK libraries such as `libcui.so` and `cui.dll`
available. It keeps existing `LD_LIBRARY_PATH` entries on Linux and `PATH`
entries on Windows.

The [launcher](../../../../src/fpas/compiler/compiler/cli/run/launch.fpas) reuses
a fresh image from the [build cache](cache.md) and removes the
temporary executable when the command ends. Use `fpas cache show --kind run`
to inspect saved run images. Use `--progress text` to see build and reuse
events on stderr, or `--progress off` to keep stderr free of compiler progress.

[Run conformance tests](../../../../tests/fpas/compiler/conformance/cli/run.fpas) cover
argument forwarding, terminal input, cache reuse, cleanup, and SDK library lookup.

## Preview writes

Use `init project --dry-run NAME` to see the manifest and entry paths.
`runtime build --dry-run` shows the archive path without building.
See [editing](editing.md), [lint](lint.md), [formatting](formatting.md)
and [profiling](profiling.md) for command-specific previews.

## Structured output

Use the global `--json` option before or after a command to write its report
to stdout. Set `FPAS_OUTPUT=json` to select this mode for all invocations.
Use `--json=false` to override the environment.
Run `fpas --version` to see `fpas native` and the executable fingerprint.
Run `fpas --help --json` for root help, `fpas COMMAND --help --json` for one command's arguments, options, and examples, `fpas schema --summary --json` for a compact index, `fpas schema COMMAND --json` for one command group, or `fpas schema --json` for the complete catalog.
A parent command such as `cache` without a subcommand prints help in text mode
and returns a usage diagnostic in JSON mode.
Pass `--` before options for the program that FPAS starts.

```sh
fpas check --json main.fpas
fpas --json cache show --limit 20
fpas build --json --progress=jsonl app.fpasproj >build.json 2>progress.jsonl
```

Batch commands write one JSON object. Usage and compiler failures include
`version`, `positionEncoding`, and a `diagnostics` array. Commands can add
result fields such as `targets`, `exitCode`, or `tests`. Use the process exit
status and the [diagnostic fields](diagnostics.md) to handle failures.

- `query outline` and `query dependencies` default to text and accept `--json`. Other queries and `refactor` return JSON.
- [Debug](debugging.md#reading-events) writes JSON Lines in JSON mode.
- `run --json` captures the first 1 MiB per program stream in `stdout` and `stderr`.
  Invalid UTF-8 uses `stdoutHex` or `stderrHex` instead. An overflow sets `truncated`
  and the compiler continues draining the streams. A timeout sets `timedOut`.
  Compiler progress stays on the compiler's stderr.
- `fmt --json` reports in-place changes. `fmt --check --json` reports formatting
  drift. Select one output mode when you use `--diff`, `--list`, or `--stdout`.
- `profile run --output FILE` saves the report and relays the program streams.
  The file option takes precedence over the environment default.

[Output conformance tests](../../../../tests/fpas/compiler/conformance/cli/outputmode.fpas)
check the option, the environment default, and the output streams.

## Following progress

Select text or JSON Lines on stderr with `--progress`. See [progress modes and events](cli-progress.md).

## Inspecting the installed toolchain

Use [`fpas env`](../../tools/environment.md) to check the selected SDK source roots, target and runtime archive.
Use [the JSON report](../../tools/environment.md#read-the-json-report) to identify which setting selected each directory.
Use `fpas runtime build` to validate or build the [runtime archive](../build/runtime-archive.md).
The [standard-library build command](../build/unit-objects.md#prebuilt-standard-library-archive) generates `std/std.fplib` with the SDK index, checked units and native objects.

See the [SDK root tests](../../../../tests/fpas/compiler/conformance/cli/sdkroots.fpas).

## Managing build caches

Use [`fpas cache show` and `fpas cache clear`](cache.md) to inspect, limit, or clean disk usage.
Use `--runtime-cache-dir DIR` to select the [shared runtime cache](cache.md#runtime-unit-cache).

## Creating a starter project

Each template creates a new directory `NAME/` and a project file `NAME/NAME.fpasproj`.
Choose a single [FPAS identifier](../../language/basics/comments.md#identifiers) as the name.
For `library` and `tests`, the SDK reserves `Std` in any letter case.
Use `--dry-run` to preview the paths. Add `--json` to read the `project` and `entry` paths.
FPAS refuses to replace an existing directory.

| Create the directory | Check the result |
| --- | --- |
| `fpas init project Hallo` | `fpas run Hallo/Hallo.fpasproj` prints a greeting. |
| `fpas init library Logic` | `fpas check Logic/Logic.fpasproj` checks the exported `Logic` unit. |
| `fpas init tests Checks` | `fpas test Checks/Checks.fpasproj` runs `Checks.Example`. |
| `fpas init gui Preferences` | `fpas run Preferences/Preferences.fpasproj` opens a window. See [desktop setup](../../std/ui/gui/first-app.md). |
| `fpas init tui Inbox` | `fpas run Inbox/Inbox.fpasproj` opens an interactive terminal view. See [terminal setup](../../std/ui/tui/first-app.md). |

```sh
bin/fpas init project Hallo
bin/fpas build Hallo/Hallo.fpasproj
./Hallo/Hallo
```

`init project NAME` creates a new directory in the working directory with
`NAME.fpasproj` and `main.fpas`. The program prints `Hello from FPAS`.
The command prints the created files, the build command and the executable path.
On Windows, start `.\Hallo\Hallo.exe`.

Exit status `0` means the project was created, `1` means the target
already exists or a filesystem operation failed, and `2` means the
arguments are invalid. Use `fpas init project --help` for examples.

## Looking up the standard library

Use [`fpas doc`](api-lookup.md) to look up units, signatures, source locations, and examples.
Use `fpas doc --search read` to search guides and public SDK declarations or `fpas doc FP5206` to explain a diagnostic code.
Use `fpas doc --search Button --scope Std.Ui.Gui` to search a namespace and `fpas doc Std.Ui.Gui.Views.View.Button` to inspect a variant.

## Linting

Use [`fpas lint`](lint.md) to check source layout, control flow and project
dependencies. Use `--json` for rule IDs and source ranges.

## Find and read files

Use [query dependencies and test --affected](affected-tests.md) to trace imports and select tests for changed files.
Use [files, search, read, and query outline](browsing.md) for paths, matching lines, source ranges, and nested declarations.

## Create and edit files

Use [new and edit](editing.md) to create a unit or test, replace text, or preview a patch.

## Source queries and refactoring

Use [checked source queries](source-queries.md) to inspect types, declarations,
references, callers, and callees. Use [`query type`](source-queries.md#querying-a-checked-type) on the initializer to read its type even when the binding has an error.
Use [`query complete`](source-queries.md#completing-incomplete-source)
to find members and expected argument types in incomplete code.
Use [checked refactoring](refactoring.md) to preview and apply a symbol rename.
Use [declaration changes](transformations.md) to edit imports, update callers, and validate a set of edits.

## Debugging a program

Use `fpas debug` to set breakpoints, step through source, and inspect bindings.
Debug sessions cache executables with debugger instrumentation.
See [Debugging FPAS programs](debugging.md) for batch commands and live JSON Lines sessions.

## Profiling a program

Use `fpas profile run` to measure routine timing, line hotspots, managed and raw/C allocations, ARC commits,
host operations, and call stacks. Use `fpas profile self [INPUT]` to measure an uncached compiler build.
Both commands accept `--sample`, `--compare FILE`, `--format text|json|folded`, `--sort`, `--filter`,
`--min-percent`, `--runs`, `--warmup`, `--limit N`, and `--summary`.
Use `fpas profile compare BEFORE AFTER` to compare saved reports with optional `--limit N` and `--output FILE`.
Use `--json` for one JSON document on stdout or `--output FILE` to save the report while relaying program streams.
See [Profiling FPAS programs](profiling.md) for the report schema and findings.

## Checking sources and projects

Use [`fpas check`](checking.md) to analyze sources without writing an executable.

### Project checks

Read [project check results](checking.md#project-checks) for failures and blocked dependencies.
See the [project check command](../../../../src/fpas/compiler/compiler/cli/commands/projectcheck.fpas).

### Applying diagnostic corrections

Use [`check --fix`](checking.md#applying-diagnostic-corrections) to preview or apply suggested edits.

## Checking source formatting

Use [`fpas fmt`](formatting.md) to format files, preview changes, or check a workspace.

## Compiler diagnostics

See [diagnostic messages and JSON fields](diagnostics.md) for source ranges, related locations, and edits.

## Running a test suite

Use [`fpas test`](testing.md) to discover and run tests in a project or workspace.
Use `--fail-fast` to stop scheduling after a failure, `--rerun-failed` to
repeat saved failures, and `--debug --filter NAME` to debug one case.
Use [`Std.Test.Terminal`](terminal-testing.md) to drive a built executable from a test unit.

## Diagnostic codes

Look up a diagnostic by its [FPAS code](diagnostics.md#diagnostic-codes).

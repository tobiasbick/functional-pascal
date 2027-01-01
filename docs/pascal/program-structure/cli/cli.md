# CLI and diagnostics

## Compiler invocation

With an [extracted SDK](../build/distribution.md#release-archives) on your `PATH`, run `fpas`.
In a source checkout, run `bin/fpas` on Linux, FreeBSD, or WSL, and `.\bin\fpas.exe` in Windows PowerShell.
The examples below use Linux paths in a source checkout.
To update the compiler itself, [bootstrap the checkout](../build/bootstrap.md#verify-a-change) once.
Then run [`fpas sdk build`](../build/sdk-driver.md) from the repository root.
Use [`fpas sdk test`](../build/sdk-driver.md#test-selection) to run affected checks after a successful `fpas sdk test --all`.
Run [`fpas sdk web`](../compiler/web.md#test-the-browser-host) to verify the CUI browser module. Use `--update` to replace the bundled module.
Use `fpas sdk dist` to package the SDK and `fpas sdk clean` to remove development outputs.
Run [`fpas sdk snapshot NEW_DIRECTORY`](../build/snapshot.md) to generate Stage 1 sources for this host.

```sh
bin/fpas build source.fpas ./program
bin/fpas build --json source.fpas ./program
bin/fpas build app.fpasproj
bin/fpas build --json fpas.workspace build
bin/fpas check source.fpas
```

A native program build produces an executable. A native source build requires an output path.
For an [FPASM unit](../compiler/fpasm.md), check the `.fpasm` file and build the program that imports it.
Run `fpas doc Std.Execution.Atomics` for shared cells or `fpas doc Runtime.Memory.AtomicLoadU64` for [raw atomic access](../compiler/atomics.md#raw-memory).
Run `fpas doc fpasm` for a caller and a checked search with [CPU variants](../compiler/fpasm.md#cpu-variants).
Use `fpas doc Std.Bytes.Scan.UntilEither --json` to list the supported sets for a standard routine.
By default, `build`, `run` and `test` use development mode and can reuse [unit objects](../build/unit-objects.md).
Pass `--release` to enable whole-program optimization. Use this mode to measure program performance.
For a single program source, `--exe` makes the default executable output explicit.
Use `--target TARGET` with `check` or `build` for a source, project or workspace.
Native builds accept `windows-x86_64`, `linux-x86_64`, and `freebsd-x86_64`.
`runtime build` and `runtime std-lib` also accept `--target TARGET` for those three native targets.
The default is the native host shown by `fpas env`.
Native x86-64 targets accept `--exe`. WebAssembly targets reject it.

Project and workspace builds use their manifest output paths by default.
To override them, pass a filename for a program project or a directory for a test project or workspace.
Building a `units` project checks its sources and produces no executable.
Use `--` before a path that starts with a hyphen.
See [Projects and workspaces](../projects/projects.md).

FPAS reuses an executable when the build mode, inputs, toolchain and output match the saved build.
Otherwise, it replaces each affected executable independently after successful native compilation.
In a workspace, all source checks finish before publication.

FPAS stores build records in the [cache directory](../projects/projects.md#cache-directory).
You can delete this directory and rebuild with existing executables in place.
FPAS verifies the owner and contents of an existing executable before replacing it.
Choose a different output path if the existing file was modified or belongs to another build.

`--json` adds a `targets` array to the successful diagnostic report.
Each executable has a `path` and a `status` of `built` or `reused`. A failed build returns diagnostics and a nonzero exit status.

## WebAssembly checks

Use `fpas check --target wasi-wasm32 main.fpas` to check a program for WASI.
The same selection applies to imported units, project references and the SDK runtime entry.
Use `--project NAME` to select one workspace member.

| Target | Operations accepted by the checker |
| --- | --- |
| `freestanding-wasm32` | Portable computations, platform identification and exit status |
| `wasi-wasm32` | Also standard streams, arguments, environment, clocks, random bytes and basic file operations |
| `web-wasm32` | Browser clock and CUI core bindings |

All three wasm32 targets use scalar byte operations by default.
Add `--simd128` to `check` or `build` to select the [SIMD128 profile](../compiler/wasm.md#simd128).
The compiler rejects this option for a native target.

The compiler checks [target directives](../../language/basics/target-directives.md), C types and host operations.
An unavailable operation gives `FP3095` at the use, including a reference to a routine that needs the operation.
Use a target directive to exclude the call or select a portable routine.

Run `fpas build --target freestanding-wasm32 main.fpas` to write `main.wasm`.
See [freestanding modules](../compiler/wasm.md) for entry points, error handling and engine requirements.

For a library, select a single `units` project. Repeat `--export Unit.Function` on `check` or `build`.
The unit must be in the project's exports. Select a public non-generic function with an `int32` result and only `int32` parameters passed by value.

```sh
fpas check --target freestanding-wasm32 --export Calc.Add --export Calc.Echo calc.fpasproj
fpas build --target freestanding-wasm32 --export Calc.Add --export Calc.Echo calc.fpasproj calc.wasm
```

With no selected exports, a `units` build only checks the units.
Use `fpas build --target wasi-wasm32 main.fpas` for a [WASI Preview 1 command](../compiler/wasi.md).
Use `fpas build --target web-wasm32 main.fpas` for a [browser program](../compiler/web.md). Copy the SDK's `web/` files alongside `main.wasm`.
The compiler leaves an existing output untouched on failure.

## Command help

```sh
fpas --help
fpas test --help
fpas cache show --help
```

Run `fpas` or `fpas --help` for agent instructions, commands and global options.
You can pass global options such as `--json`, `--progress`, SDK roots and cache settings before or after a subcommand.
Subcommand help lists local arguments, options and examples.
Read `fpas doc language` for syntax and `fpas doc --topics` for installed guides.

| JSON command | Result |
| --- | --- |
| `fpas --help --json` | `globalOptions` and top-level command summaries |
| `fpas COMMAND --help --json` | Only the selected command, its local options and its direct `subcommands` |
| `fpas schema --summary --json` | Compact index of public commands |
| `fpas schema COMMAND --json` | One command group |
| `fpas schema --json` | Full catalog. Internal commands have `"internal":true`. |

Each schema includes `exitCodes` and per-command `defaultFormat`.
A parent command without a subcommand prints text help or returns a JSON usage diagnostic.
Help, diffs, status and diagnostics use ANSI color only on a supported terminal with `NO_COLOR` unset.

See the [command help tests](../../../../tests/fpas/compiler/conformance/cli/help.fpas).

## Correct a command

Invalid arguments give exit status 2. Text diagnostics go to stderr.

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
`fpas run` returns the program's exit code from 0 to 255. On Linux and FreeBSD, a signal
exit uses 128 plus the signal number. Build errors use the compiler
diagnostics and prevent the program from starting. A runtime failure writes
its stack trace to stderr. See [runtime diagnostics](../compiler/native-compiler.md#runtime-diagnostics).

FPAS adds the directory containing the compiler to the child's library
search path. This makes SDK libraries such as `libcui.so` and `cui.dll`
available. It keeps existing `LD_LIBRARY_PATH` entries on Linux and FreeBSD and `PATH`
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
For command discovery, see [help and schema](#command-help).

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

## Generating JSON codecs

Use [`fpas codec json`](../../std/text/json/codec.md#generating-record-codecs) to generate typed
JSON encoders and decoders from checked record declarations.
Pass `--type UNIT.RECORD`, `--unit NAME`, and `--output FILE`.
Add `--allow-unknown` to ignore unknown object keys.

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

Use [`fpas doc`](api-lookup.md) for signatures, source locations, examples and diagnostic codes.
[Search the SDK](api-lookup.md#search-the-sdk) by name or namespace with `fpas doc --search Button --scope Std.Ui.Gui`.

## Linting

Use [`fpas lint`](lint.md) to check source layout, control flow and project
dependencies. Use `--json` for rule IDs and source ranges.

## Find and read files

Use [query dependencies and test --affected](affected-tests.md) to trace imports and select tests for changed files.
Use [files, search, read, and query outline](browsing.md) for paths, matching lines, source ranges, and nested declarations.

## Create and edit files

Use [new and edit](editing.md) to create a unit or test, replace text, or preview a patch.

## Source queries and refactoring

Use [source queries](source-queries.md) for declarations, references, callers and callees.
[Inspect types](source-queries.md#querying-a-checked-type) in code with errors or [complete](source-queries.md#completing-incomplete-source) members and arguments in unfinished code.
Preview and apply a [rename](refactoring.md) or [change declarations and their callers](transformations.md).

## Debugging a program

Use `fpas debug` to set breakpoints, step through source, and inspect bindings.
Debug sessions cache executables with debugger instrumentation.
See [Debugging FPAS programs](debugging.md) for batch commands and live JSON Lines sessions.

## Profiling a program

Use [`fpas profile run`](profiling.md) for program timing, allocation, ARC, host calls and call stacks.
Use `fpas profile self [INPUT]` for an uncached compiler build or `fpas profile compare BEFORE AFTER` for saved reports.
See [options and streams](profiling.md#options-and-streams) for sampling, filtering and report formats.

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

# Tooling and CLI

Run the SDK compiler on your `PATH` or use its full path.
Run `fpas --help --json` for root help, `fpas COMMAND --help --json` for one command, or `fpas schema --json` for the complete catalog. See the [agent reference](README.md).

For `FP0001` with exit status 2, read `diagnostics[].message` in the JSON report.
If the report includes a [usage code](../program-structure/cli/cli.md#correct-a-command),
check `suggestions` for spelling and `inputs` for local manifests. Select a command
that matches the task. The `examples` can refer to files outside the current directory.

## Compiling and running FPAS

For a [typed kernel](fpasm.md), run `fpas check search.fpasm` and build the importing program.
Run `fpas doc fpasm` for an AVX2 search with a baseline. Use `fpas fmt` and `fpas query` with both file types.
Run `fpas doc Std.Bytes.Scan.UntilEither` to list the SDK search variants.
Use `fpas doc Std.Execution.Atomics.CompareExchangeU64` to check the return value and memory order.
Run `fpas doc Runtime.Memory.AtomicLoadI32` for the raw address requirements.

For a single source file, pass an output path to `build`. Start the executable directly.
Development builds can reuse checked standard units and native code from the SDK.
Pass `--release` to `build`, `run`, or `test` for whole-program optimization.
On Linux or WSL, use these commands.

```sh
fpas check main.fpas
fpas build main.fpas ./app
./app
```

In Windows PowerShell, run `fpas build main.fpas app.exe` and then `.\app.exe`.
For an explicit output path, the compiler uses the exact filename you supply.

## Project and workspace manifests

Start a new directory with `fpas init project Demo`, `fpas init library Logic`, `fpas init tests Checks`, `fpas init gui Preferences`, or `fpas init tui Inbox`.
Use `--dry-run` to preview the files. Each template creates its own `NAME/NAME.fpasproj`.

A `.fpasproj` is a JSON object with `"version": 1`, a nonempty `name` and a `kind`.
Optional fields for all kinds are `root` (defaults to `"."`), `references` (direct library paths), and `cacheDir`.

| `kind` | Fields for this kind |
| --- | --- |
| `program` | Require `entry` (program file). Optional fields are `namespaces` and `output`. |
| `units` | Require nonempty `namespaces` and `exports` (public unit names). Only SDK libraries use `standard`. |
| `tests` | For annotated tests, supply nonempty `namespaces` and omit `entries`. For standalone test programs, supply nonempty `entries`. Optional `outputDir` selects where `fpas build` writes the test binaries. |

Use only the listed fields. FPAS finds units from [namespaces](../program-structure/projects/projects.md#namespaces) under `root`.
The source path for `App.Logic` is `app/logic.fpas`. A namespace and its descendants have one owner.
Resolve manifest paths from the containing directory, including `references`, even when `root` points elsewhere.

A `.workspace` is a JSON object with `"version": 1`, a nonempty array of unique `projects` paths, and an optional `cacheDir`.
Membership alone gives no import access. Add the library to the consumer's `references` and the unit to the library's `exports`.
Use the case-sensitive project `name` with `--project`. Run `fpas doc projects --json` for both schemas.
For a build, `--json` returns each executable path in `targets[].path`. A `units` project produces no executable.
See [projects and workspaces](../program-structure/projects/projects.md) and [compiler invocation](../program-structure/cli/cli.md#compiler-invocation).

## Choose a command

| Task | Command | Read |
| --- | --- | --- |
| List global or command options | `fpas --help`, `fpas schema --summary --json`, or `fpas schema COMMAND --json` | [Command help](../program-structure/cli/cli.md#command-help) |
| Read the agent reference | `fpas doc language` | [Agent reference](README.md) |
| Find SDK declarations by name, type, or comment | `fpas doc --search read --json --limit 10` | [SDK search](../program-structure/cli/api-lookup.md#search-the-sdk) |
| Explain a compiler or runtime diagnostic | `fpas doc FP5206 --json` | [Diagnostic explanations](../program-structure/cli/diagnostics.md#explain-a-diagnostic) |
| Inspect the compiler, target, and standard library and runtime source paths | `fpas env --json` | [Installed toolchain](../program-structure/cli/cli.md#inspecting-the-installed-toolchain) |
| Rebuild the runtime for the installed target | `fpas runtime build --force` | [Runtime archive](../program-structure/build/runtime-archive.md) |
| Create a project in a new directory | `fpas init project Demo` | [Starter projects](../program-structure/cli/cli.md#creating-a-starter-project) |
| Check all sources and get diagnostics | `fpas check --json fpas.workspace` | [Compiler diagnostics](../program-structure/cli/diagnostics.md) |
| Select a named workspace project | `fpas check --project NAME fpas.workspace` | [Workspace selection](../program-structure/projects/projects.md#selecting-one-workspace-project) |
| Build and run a program | `fpas run --stdin-mode=null --timeout-ms 30000 --json app.fpasproj -- input.txt` | [Running a program](../program-structure/cli/cli.md#running-a-program) |
| Preview compiler-provided edits | `fpas check --fix --dry-run --json main.fpas` | [Diagnostic corrections](../program-structure/cli/checking.md#applying-diagnostic-corrections) |
| Format a project or check its layout | `fpas fmt app.fpasproj` or `fpas fmt --check --list app.fpasproj` | [Formatting](../program-structure/cli/formatting.md) |
| Preview formatting changes as a unified diff | `fpas fmt --diff main.fpas` | [Formatting](../program-structure/cli/formatting.md#command-line) |
| Format generated source through stdin | `fpas fmt --stdin < generated.fpas` | [Standard input](../program-structure/cli/formatting.md#standard-input) |
| Find dependency and structure problems | `fpas lint --json fpas.workspace` | [Lint](../program-structure/cli/lint.md) |
| Verify desktop messages inside a CUI frame | `fpas test TESTS.fpasproj` with `Std.Test.Gui` | [GUI tests](../std/ui/gui/host.md#verification) |
| Check a window backend and renderer | Run the [renderer probe](../std/ui/gui/renderer-tests.md) with the requested renderer and backend. | [CUI build options](../program-structure/build/cui-build.md) <!-- repository-only --> |
| Inspect desktop controls | Use `Find` for named controls, `Role` for passive widgets and `Parts` for child input. Pass primary shortcuts to `StepWithShortcuts`. | [Frame observations](../std/ui/gui/testing.md#inspect-a-frame) |
| Exercise a view on the current desktop | Reuse a `Std.Test.Gui.Run` callback with `RunWindow` and inspect each `Step` result. | [Controlled frames](../std/ui/gui/testing.md#step-through-a-window) |
| Verify native window events | Start a `Std.Test.Gui.Window` executable without arguments. Use an unlocked Windows session or install Xvfb on Linux. | [OS tests](../std/ui/gui/testing.md#os-window-tests) |
| Verify an interactive terminal program | `fpas test TESTS.fpasproj` with `Std.Test.Terminal` | [Terminal tests](../program-structure/cli/terminal-testing.md) |
| Find consumers | `fpas query dependencies fpas.workspace --file shared.fpas --json` | [Import chains](../program-structure/cli/affected-tests.md#inspect-imports) |
| Select affected tests | `fpas test fpas.workspace --affected --plan edits.json --list --json` | [Test selection](../program-structure/cli/affected-tests.md) |
| Discover or run tests | `fpas test --list fpas.workspace` or `fpas test --json fpas.workspace` | [Testing](../program-structure/cli/testing.md#running-tests) |
| Rerun failed tests | `fpas test --rerun-failed fpas.workspace` | [Rerun failures](../program-structure/cli/testing.md#rerun-failures) |
| Debug one test case | `fpas test --debug --filter NAME TESTS.fpasproj` | [Debug a test case](../program-structure/cli/testing.md#debug-one-test-case) |
| List paths and find text | `fpas files --tree` and `fpas search "Duplicate name" --path src` | [File selection](../program-structure/cli/browsing.md) |
| Inspect a file with syntax errors | `fpas query outline main.fpas` and `fpas read main.fpas --symbol Main.Run` | [Read source](../program-structure/cli/browsing.md#read-a-file-or-declaration) |
| Search declarations and inspect references, types, or callers | `fpas query find fpas.workspace --name ReadText` | [Source queries](../program-structure/cli/source-queries.md) |
| Read an initializer type even when a binding is wrong | `fpas query type main.fpas --file main.fpas --line 4 --column 27` | [Checked types](../program-structure/cli/source-queries.md#querying-a-checked-type) |
| Find completions and expected types in incomplete source | `fpas query complete app.fpasproj --file main.fpas --line 5 --column 18` | [Source completion](../program-structure/cli/source-queries.md#completing-incomplete-source) |
| Create a unit or test | `fpas new unit App.Clock --project-file app.fpasproj` and `fpas new test Tests.Clock --project-file tests.fpasproj` | [Create files](../program-structure/cli/editing.md) |
| Preview a text change | `fpas edit main.fpas --replace Draft --with Ready --dry-run --json` | [Apply a preview](../program-structure/cli/editing.md#save-and-apply-a-preview) |
| Change a declaration | `fpas refactor replace fpas.workspace --symbol Demo.Read --stdin` | [Check callers](../program-structure/cli/transformations.md) |
| Check an edit plan | `fpas refactor validate fpas.workspace --plan edits.json --fmt` | [Validate edits](../program-structure/cli/transformations.md#check-a-set-of-edits) |
| Preview a rename | `fpas refactor rename fpas.workspace --symbol Demo.Read --new-name Load` | [Refactoring](../program-structure/cli/refactoring.md#previewing-a-rename) |
| Stop when a local has a specific value | `fpas debug app.fpasproj --command "break main.fpas:42 if Count = 2" --command continue --command "locals --filter Count"` | [Debugger commands](../program-structure/cli/debugging.md#commands) |
| Compare profiles | `fpas profile compare --json before.json after.json` | [Comparison](../program-structure/cli/profiling.md#compare-two-reports) |
| Measure compiler phases and memory | `fpas profile self --sample --json app.fpasproj` | [Compiler profiling](../program-structure/cli/profiling.md#profile-the-compiler) |
| Measure time, allocations and ARC | `fpas profile run --json app.fpasproj` | [Profiling](../program-structure/cli/profiling.md) |
| Record compiler and runtime baselines | `fpas build benchmarks/runner/benchmarks.fpasproj` | [Benchmarks](../program-structure/cli/benchmarks.md) <!-- repository-only --> |
| Inspect build and analysis caches | `fpas cache show --json fpas.workspace` | [Cache commands](../program-structure/cli/cache.md) |

Use [`--json`](../program-structure/cli/cli.md#structured-output) for structured output.
Read the exit status and diagnostics after each check or build. Read JSON reports from stdout.
For unattended runs, read stdout and stderr separately from the JSON report and check `timedOut` and `truncated`.
Use `read --json` and pass its `hash` to `edit --expected-hash`. Bound large pages and previews with `--max-bytes`.
A format check returns 3 for drift, 2 for usage errors and 1 for failed inputs.
For a [local type error](../program-structure/cli/diagnostics.md#check-a-local-binding), read `expectation.expected` and `expectation.found`. A `partial` type query returns a type and diagnostics with exit code 1.
`check` and `build` must report the same language diagnostics for the same source and options.
If they disagree or `build` reports `FP9001`, report a compiler defect. Include the source and both commands.
With `--progress=jsonl`, read progress events from stderr. Query lists return `nextCursor` when another page is available.
See [progress](../program-structure/cli/cli-progress.md) and [paging](../program-structure/cli/source-queries.md#paging-result-lists).

## Create a test project

Create a `tests/` directory. Save this complete manifest as `tests/tests.fpasproj`.

```json
{
  "version": 1,
  "name": "app-tests",
  "kind": "tests",
  "root": "..",
  "namespaces": ["Tests"]
}
```

Run these commands from the parent of `tests/`.
`fpas new test --project-file` requires an existing manifest. It creates the test unit.

```sh
fpas new test Tests.Smoke --project-file tests/tests.fpasproj
fpas test --list tests/tests.fpasproj
fpas test tests/tests.fpasproj
```

The first command creates `tests/smoke.fpas` with the unit `Tests.Smoke`.
The list shows `Tests.Smoke.Example`. The test run prints `PASS Tests.Smoke.Example`.
Replace the generated assertion with a check for your application.

`root` resolves relative to the manifest. Here it selects the parent of `tests/`.
The namespace `Tests` selects `tests.fpas` if present and all units under `tests/`.
FPAS discovers annotated tests in these units. Omit `entry` and `entries`.
The manifest does not accept `sources`, `files`, or `include`.

## Choose a test for an application

| What to check | How to test it |
| --- | --- |
| Validation, state changes, or timers | Call a unit function with known inputs and time. Check the result with `Std.Test.Assert`. |
| Desktop layout and messages | Use `Std.Test.Gui` inside a frame. See `fpas doc gui-testing`. |
| MVU focus, layout, or rendered cells | Send events to `Std.Ui.Tui.Headless` in the test process. |
| Executable startup, terminal input, or exit | Use `Std.Test.Terminal` with the built executable. See `fpas doc terminal-testing`. |

## Share application logic with tests

Keep the clock and terminal in the program. Put the rules in an exported unit.
For example, a timer displays `waiting` for five seconds and then exits.
Its state is a deadline. Tests supply the current time without waiting.

Start in a new directory with this layout.

```text
timer/
  timer.workspace
  timer.fpasproj
  main.fpas
  app/
    logic.fpasproj
    timer.fpas
  tests/
    tests.fpasproj
    timer.fpas
```

Save the shared project as `app/logic.fpasproj`. Only this project owns `App`.

```json
{
  "version": 1, "name": "logic", "kind": "units",
  "root": "..", "namespaces": ["App"], "exports": ["App.Timer"]
}
```

Save the rule as `app/timer.fpas`.

```pascal
unit App.Timer;

// Return the milliseconds from Now to Deadline, or zero when the timer has expired.
public function Remaining(Deadline: uint64; Now: uint64): uint64;
ensures (Value: uint64): Value <= Deadline;
begin
  if Now >= Deadline then
    return 0;
  end if;

  return Deadline - Now;
end function;

end unit;

```

Save the test project as `tests/tests.fpasproj`. Resolve each reference from its own manifest directory.

```json
{
  "version": 1, "name": "timer-tests", "kind": "tests",
  "root": "..", "namespaces": ["Tests"], "references": ["../app/logic.fpasproj"]
}
```

Save the test as `tests/timer.fpas`. Check the instant before expiry, the deadline, and a late wake-up.

```pascal test
unit Tests.Timer;

uses Std.Test as Test;
uses Std.Test.Assert as Assert;

uses App.Timer as Timer;

@Test.Fact
procedure DeadlineExpires();
begin
  Assert.Equal(cast 1 as uint64, Timer.Remaining(5000, 4999));
  Assert.Equal(cast 0 as uint64, Timer.Remaining(5000, 5000));
  Assert.Equal(cast 0 as uint64, Timer.Remaining(5000, 5100));
end procedure;

end unit;

```

Save the program project as `timer.fpasproj`. Reference the same library as the tests.

```json
{
  "version": 1, "name": "timer", "kind": "program",
  "entry": "main.fpas", "references": ["app/logic.fpasproj"]
}
```

Save the event loop as `main.fpas`. Use a monotonic clock for elapsed time.
Wait for input until the deadline. After each event, calculate the remaining time again.
Zero makes `ReadEvent` poll, so handle expiry before the call.

```pascal
program TimerDemo;

uses Std.Console as Console;
uses Std.Time as Time;
uses Std.Ui.Tui as Tui;

uses App.Timer as Timer;

begin
  using const Session: Console.Terminal := Console.OpenTerminal().Unwrap();
  const Origin: Console.Cell := Console.Cell(Column := 0, Row := 0);
  const Deadline: uint64 := Time.MonotonicMilliseconds().Unwrap() + 5000;
  var Redraw: boolean := true;

  while true do
    if Redraw then
      discard Tui.Draw(Session, Origin, 'waiting', Tui.Style()).Unwrap();
      Redraw := false;
    end if;

    const WaitMs: uint64 := Timer.Remaining(Deadline, Time.MonotonicMilliseconds().Unwrap());
    if WaitMs = 0 then
      break;
    end if;

    case Console.ReadEvent(Session, WaitMs).Unwrap() of
      when Some(Console.Event.TextEntered('q', _)), Some(Console.Event.InputClosed):
        break;
      when Some(Console.Event.Resized(_)):
        Redraw := true;
      when Some(_), None:
        null;
    end case;
  end while;
end;

end program;

```

Save the workspace as `timer.workspace` in `timer/`.

```json
{
  "version": 1,
  "projects": ["app/logic.fpasproj", "timer.fpasproj", "tests/tests.fpasproj"]
}
```

Run these commands from `timer/` in an interactive terminal.

```sh
fpas check timer.workspace
fpas test --project timer-tests timer.workspace
fpas build timer.fpasproj ./timer.exe
./timer.exe
```

The workspace test prints `PASS`, the project path, and `:: Tests.Timer.DeadlineExpires`.
The program exits at the deadline or when you press `q`.
For repeated updates, advance the deadline after each tick. Redraw only when the visible state or terminal size changes.

## Testing terminal applications

Write terminal cases as FPAS test routines and run them with `fpas test`.
Build the executable, then start it with `Std.Test.Terminal` and an observation
from `Observe(Columns, Rows, TimeoutMs)`. Bind the process with `using const`.

Each case starts in the test manifest directory. For `tests/tests.fpasproj` and `timer.exe` in the parent directory,
use `'../timer.exe'` in `Terminal.Start`. Changing `root` or the build output directory leaves the working directory unchanged.
Check the requested executable, working directory and resolved path if `Unwrap` reports `NotFound`.

Send typed `Console.Event` values for keys and mouse input. Use `Resize` to
change the viewport. After each action, wait for the intended screen change
with `ExpectText`, `ExpectLine`, or `ExpectCell`. Use `ExpectExit` to check
the exit code and consume the remaining output.
[Terminal tests and complete example](../program-structure/cli/terminal-testing.md)

Use `Std.Ui.Tui.Headless` to send events directly to an MVU session and inspect
its model, focus, and rendered cells.
[Headless sessions](../std/ui/tui/host.md#headless-sessions)

## Standard library

Set `FPAS_STD_ROOT` and `FPAS_RUNTIME_ROOT` to use SDK source trees during development.
Use `fpas env --json` to check the selected paths. [SDK source roots](../program-structure/cli/cli.md#inspecting-the-installed-toolchain)

Use `fpas doc Std` to list installed units. Use `fpas doc Std.Io.Fs.File.ReadText` to inspect one declaration.
See the [standard library index](../std/README.md). <!-- repository-only -->

## Heap settings

Set heap variables in the environment of the executable.
Use `FPAS_NATIVE_ARC_LIMIT=256MiB` to limit managed bytes to 256 MiB.
Set `FPAS_NATIVE_ARC_STATS=1` to print heap statistics to stderr at exit.
For diagnostics, `FPAS_NATIVE_ARC_AUDIT` checks reference counts and `FPAS_NATIVE_ARC_STRESS` forces a commit before each managed allocation.
Remove these variables to disable the checks.
See [heap settings](../program-structure/compiler/native-heap.md#heap-settings) for the limit units and statistics fields. <!-- repository-only -->

<!-- repository-only -->
## Rebuilding after a compiler change

The [CLI declarations](../../../src/fpas/compiler/compiler/cli/commands/commandline.fpas) define commands and their help text.
Follow the [bootstrap build](../program-structure/build/bootstrap.md) to rebuild the native compiler and run its tests.
<!-- /repository-only -->

## Check a local SDK

Save this program as `probe.fpas`. Run `fpas check probe.fpas` and then `fpas run probe.fpas`.
The second command also builds the program and executes the assertion.

```pascal run
program AgentTooling;

uses Std.Console as Console;
uses Std.Test.Assert as Assert;

begin
  Assert.Equal('FPAS', 'FP' + 'AS');
  Console.WriteLn('ok');
end;

end program;

```

```text stdout
ok
```

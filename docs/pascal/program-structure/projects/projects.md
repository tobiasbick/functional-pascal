# Workspaces and projects

FPAS organizes multi-file programs, shared unit libraries, and test suites with
JSON workspace (`*.workspace`) and project (`*.fpasproj`) files. Relative paths
resolve from the manifest's directory using `/` separators.

## Project files (`*.fpasproj`)

Every project file is a UTF-8 JSON object with `"version": 1`, a non-empty
`"name"`, and a `"kind"` of `"units"`, `"program"`, or `"tests"`. Unknown keys
and duplicate object keys are errors.

| Field and JSON type | `units` | `program` | `tests` | Meaning and default |
| --- | --- | --- | --- | --- |
| `version` integer | required | required | required | Use `1`. |
| `name` string | required | required | required | Nonempty project name, for example `"demo-tests"`. |
| `kind` string | `"units"` | `"program"` | `"tests"` | Required. Selects the fields below. |
| `root` string | optional | optional | optional | Directory for [namespace paths](#namespaces). Defaults to `"."` beside this manifest. |
| `namespaces` string array | required | optional | required without `entries` | Namespace owners, for example `["App"]`. Defaults to no units where optional. |
| `exports` string array | required | forbidden | forbidden | At least one public unit, for example `["App.Logic"]`. |
| `standard` boolean | optional | forbidden | forbidden | Reserved for SDK projects. Defaults to `false`. |
| `references` string array | optional | optional | optional | Direct library paths, for example `["app/logic.fpasproj"]`. Defaults to `[]`. |
| `entry` string | forbidden | required | forbidden | Program source, for example `"main.fpas"`. |
| `output` string | forbidden | optional | forbidden | Executable path, for example `"out/demo.exe"`. Defaults to the platform executable name beside the manifest. |
| `subsystem` string | forbidden | optional | forbidden | Windows PE subsystem: `"console"` (default) or `"gui"`. `"gui"` hides the console window on Windows and is ignored on Linux. |
| `entries` string array | forbidden | forbidden | optional | Nonempty standalone program list, for example `["smoke.fpas"]`. Omit for annotated tests. |
| `cacheDir` string | optional | optional | optional | Persistent compiler cache. Defaults to `".build"` for a direct build. |
| `outputDir` string | forbidden | forbidden | optional | Directory for test executables from `fpas build`, for example `"out"`. Defaults to the manifest directory. |

### Examples

Create these files under a new `demo/` directory. The program and test both import the same library.
The arrows show direct references. Listing projects in the workspace leaves these dependencies unchanged.

```text
demo/
  demo.workspace
  demo.fpasproj           demo       -> logic
  main.fpas
  app/
    logic.fpasproj        logic
    logic.fpas
  tests/
    tests.fpasproj        demo-tests -> logic
    logic.fpas
```

Save the library manifest as `app/logic.fpasproj`. The parent of `app/` is the source root.

```json
{
  "version": 1,
  "name": "logic",
  "kind": "units",
  "root": "..",
  "namespaces": ["App"],
  "exports": ["App.Logic"]
}
```

Save the unit as `app/logic.fpas`.

```pascal
unit App.Logic;

// Return a greeting for the nonempty Name.
public function Greet(Name: string): string;
requires Name <> '';
ensures (Text: string): Text <> '';
begin
  return 'Hello, ' + Name;
end function;

end unit;

```

Save the program project as `demo.fpasproj`.

```json
{
  "version": 1,
  "name": "demo",
  "kind": "program",
  "entry": "main.fpas",
  "references": ["app/logic.fpasproj"]
}
```

Save the entry program as `main.fpas`.

```pascal run
program Demo;

uses Std.Console as Console;

uses App.Logic as Logic;

begin
  Console.WriteLn(Logic.Greet('Ada'));
end;

end program;

```

```text stdout
Hello, Ada
```

Save the test project as `tests/tests.fpasproj`.
Start each reference from the directory of the manifest that contains it.

```json
{
  "version": 1,
  "name": "demo-tests",
  "kind": "tests",
  "root": "..",
  "namespaces": ["Tests"],
  "references": ["../app/logic.fpasproj"]
}
```

Save the test unit as `tests/logic.fpas`.

```pascal test
unit Tests.Logic;

uses Std.Test as Test;
uses Std.Test.Assert as Assert;

uses App.Logic as Logic;

@Test.Fact
procedure GreetsByName();
begin
  Assert.Equal('Hello, Ada', Logic.Greet('Ada'));
end procedure;

end unit;

```

Save the following file as `demo.workspace`.

```json
{
  "version": 1,
  "projects": ["app/logic.fpasproj", "demo.fpasproj", "tests/tests.fpasproj"]
}
```

Run each command from `demo/`. Check the exit status. Workspace progress goes to stderr.
Use `--progress off` to suppress progress messages.
Expect `PASS`, the test project path, and `:: Tests.Logic.GreetsByName` from the workspace test.
The program prints `Hello, Ada`.

```sh
fpas check demo.workspace
fpas build demo.workspace
fpas test demo.workspace
fpas run demo.fpasproj
fpas check --project logic demo.workspace
fpas build --project demo demo.workspace
fpas test --project demo-tests demo.workspace
```

You can also check, build, and test the three projects directly from `demo/`.

```sh
fpas check app/logic.fpasproj
fpas build demo.fpasproj
fpas test tests/tests.fpasproj
```

The direct test prints `PASS Tests.Logic.GreetsByName` without a project path.

### Build outputs

For a direct project build, `fpas build PROJECT [OUTPUT]` interprets `OUTPUT` by project kind.
By default, FPAS writes executables beside the project manifest. Windows adds `.exe` to each default filename.

| Kind | Default filename | Override |
| --- | --- | --- |
| `program` | Project `name` | `OUTPUT` is a file path and overrides `output`. |
| `tests` without `entries` | Project `name` for the annotated suite | `OUTPUT` is a directory and overrides `outputDir`. |
| `tests` with `entries` | Each program's filename without `.fpas` | `OUTPUT` is a directory and overrides `outputDir`. |
| `units` | No executable | FPAS checks the units. |

If you specify `entries`, the runner uses only those programs. Use `namespaces` for their supporting units.
Each program must have a unique filename stem, even across directories.
The `fpas test` runner uses a temporary directory for its binaries. It runs each case in the test manifest directory.
See [Tests](../cli/testing.md) for discovery and execution.

### Common test project mistakes

| Mistake | Correction |
| --- | --- |
| List files in `sources`, `files`, or `include` | Remove these unknown fields. Select units with `namespaces`. |
| Use `tests/` as a namespace | Use `Tests`. Set `root` to the parent of `tests/` relative to the manifest. |
| Use `entry` for a test unit | Omit `entry`. Only program projects accept it. |
| List annotated units in `entries` | Omit `entries` for annotation discovery. Use it only for standalone test programs. |

Run `fpas check --json tests/tests.fpasproj`. For an invalid manifest, read the `FP1201` message and the correction in `help`.
Run `fpas doc FP1201` for a short example.

## Namespaces

Unit discovery includes `.fpas` and [`.fpasm`](../compiler/fpasm.md) files.
If both files declare the same unit, remove the duplicate or give it a different name and path.
Keep the program entry in a `.fpas` file.

`namespaces` selects the units of a project. FPAS searches the source tree, so
the manifest does not list source files.

Each name segment is one lowercase directory below `root`. The namespace
`Shop.Orders` selects these files:

- `shop/orders.fpas`, if it exists
- each `.fpas` file below `shop/orders/`

To add a unit, save its file in a selected directory. Use these rules:

- **Unit paths**: the unit `Shop.Orders.Totals` must be in
  `shop/orders/totals.fpas` below `root`. Any other path is the error `FP3000`.
- **Public units**: other projects can import only the units in `exports`.
  All other units are internal to the project. An import of an internal unit
  from another project is the error `FP3000`.
- **Programs**: a source file that declares a `program` is not a unit of the
  project. `fpas check` and `fpas lint` skip it unless `entry` or `entries`
  names it. `fpas fmt` formats it.
- **Skipped directories**: the search skips symbolic links and each directory
  with a dot in its name, such as `.build`.
- **One owner**: a namespace includes all namespaces below it. Two projects in
  one reference graph must not own the same namespace. They must not own
  `Shop` and `Shop.Orders` together. This is the error `FP1201`. The comparison
  ignores ASCII case. Projects can own siblings such as `Shop.Orders` and
  `Shop.Stock`.
- **Standard library**: in a project with `"standard": true`, `root` contains
  the units below `Std`. The namespace `Std` selects the complete `root`.

A namespace without source files is an error. A name in `exports` without a
source file is an error.

FPAS reads the directories again for each check, build, and saved test build.
A new or deleted source file makes the saved result out of date.

## Workspace files (`*.workspace`)

A workspace is a UTF-8 JSON object. The workspace in [Examples](#examples) groups a program, a library, and tests.

| Field | Type | Requirement and example |
| --- | --- | --- |
| `version` | integer | Required. Use `1`. |
| `projects` | string array | Required. List one or more member manifests, for example `["demo.fpasproj"]`. |
| `cacheDir` | string | Optional. The default is `".build"` beside the workspace. |

Each project path starts at the workspace directory. Each project declares its own references.
A workspace member can import another project's unit only if the direct reference and export rules permit it.
`"projects"` must be a non-empty array with no duplicate paths after normalization.
`check` and `build` use the same output plan to detect duplicate normalized paths.
`build` checks the plan before compiling a workspace project.
For a workspace build, `OUTPUT` always selects a directory, even with `--project`.
It overrides the member output paths. Programs and annotated suites use their default filenames.
FPAS prefixes each standalone test filename with the project name and a hyphen.
Run `fpas test WORKSPACE` to execute the test projects in manifest order.
See [Tests](../cli/testing.md) for filters, reports, and cached builds.

### Selecting one workspace project

```sh
fpas check --project logic demo.workspace
fpas build --project demo demo.workspace build
fpas test --project demo-tests demo.workspace
```

Use the case-sensitive `name` from a project manifest listed in the workspace.
FPAS reads the member manifests to resolve the name. It loads sources and
follows references for the chosen project. References remain available to the
compiler. Only the chosen project is a root for reports, builds, and test runs.
`test --project` requires a project whose kind is `tests`.

An unknown or ambiguous name exits with status `2`. To select one of several
projects with the same name, pass its `.fpasproj` path directly.
When you select a project through a workspace, FPAS uses the workspace cache
and workspace output directory rules. Check receipts, test failure history,
and test catalog cursors are scoped to the selection.

<!-- repository-only -->
See the [workspace selection and progress tests](../../../../tests/fpas/compiler/conformance/build/workspaces.fpas).
<!-- /repository-only -->

## Path resolution

| Input | Base for a relative path |
| --- | --- |
| Command argument such as `demo.workspace` | Directory where you run `fpas` |
| `projects` | Directory containing the workspace |
| `root`, `references`, `entry`, `entries`, `output`, `outputDir` | Directory containing that project manifest |
| `namespaces` and `exports` | Qualified names. FPAS maps them to source paths under `root`. |
| Resource or executable opened by a test case | Directory containing the test manifest, even when you run a workspace |

For example, `tests/tests.fpasproj` uses `"root": ".."` to find `Tests.Logic`.
The case still starts in `tests/`. To launch a sibling program one level up, use `../demo.exe` on Windows or `../demo` on Linux.

## Manifest schemas

Run `fpas doc projects --json`. The `schemas.project` object defines one branch per project kind.
The `schemas.workspace` object describes workspace fields. Use `fpas check` for source files, name rules, normalized paths, and dependency checks.

## Cache directory

Build, test, debugger, profiler, and semantic analysis records share the cache in `.build/` beside the input source, project, or workspace.
Cache entries record compact content digests of their compiler and source inputs instead of raw copies of those files.
Set `"cacheDir": "artifacts/cache"` in a project or workspace to select a different directory.
Relative cache paths start at the directory containing that manifest.
A workspace invocation uses the workspace cache for every member, including projects with their own `cacheDir`.
A direct project invocation uses the project cache. Equal filenames in separate project directories have separate records.

FPAS trims each local cache automatically on cache writes when the last sweep is at least one hour old.
The default limit is `512` MiB per cache directory and `14` days of unused age.
FPAS removes stale temporary directories, expired records, and receipts for
missing executables. If the cache exceeds its budget, FPAS removes the least
recently used records down to 75% of the budget.
Clear and sweep operations keep lock files so that builds share a stable lock.
A held publication lock protects its build receipt.
FPAS checks the complete artifact name before removal. It leaves unrelated files and directories such as `.test-data` intact.
FPAS removes a temporary build directory only when it is at least one hour old and its name matches the staging format.
The name starts with `.fpas-build-`, the 16 hexadecimal digits of the output path ID and a hyphen.
Windows adds 32 hexadecimal digits. Linux adds six letters or digits.
Use [cache options and environment variables](../cli/cache.md) to override these defaults.
Run `fpas cache show` to inspect the effective policy.

Run `fpas cache clear` to discard saved builds. The next build can replace its
own unmodified executable.
Run `fpas test` once to populate the selected cache before using `--no-build`.
The `output` and `outputDir` fields select the final executable locations.

## Resolution rules

- **Direct references**: project `P` may import its own units plus exported
  units from `P`'s direct `"references"`. Transitive references are not exposed
  automatically.
- **Reference constraints**: `"references"` may target only `"units"` projects.
  User projects may not directly reference `"standard": true` SDK projects.
  Duplicate and circular project references are errors.
- **Standard units**: standard units come from the SDK's `std.workspace` and
  need no entry in the manifest.

<!-- repository-only -->
See the [shared field definitions and schema generator](../../../../src/fpas/compiler/compiler/project/schema.fpas),
the [project reader](../../../../src/fpas/compiler/compiler/project/manifest.fpas)
and [project conformance tests](../../../../tests/fpas/compiler/conformance/build/projects.fpas).
The [namespace tests](../../../../tests/fpas/compiler/conformance/build/namespaces.fpas)
cover source discovery and cached builds.
<!-- /repository-only -->

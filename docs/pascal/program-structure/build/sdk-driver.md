# Build the SDK with the FPAS CLI

Run the [bootstrap script](bootstrap.md#verify-a-change) once on the current host.
Run `fpas sdk build` from the checkout root after a compiler edit.
Use `bin/fpas` on Linux or FreeBSD, or `.\bin\fpas.exe` on Windows, if `bin/` is outside your `PATH`.
Use the [shell](../../../../build.sh) or [PowerShell](../../../../build.ps1) wrapper to start the saved compiler directly.

## Bootstrap

The [bootstrap scripts](bootstrap.md#verification-entry-points) create a private directory under `.bootstrap/`.
They compile Stage 1 there and run `stage1 sdk bootstrap SEED`.
Only the running Stage 1 executable in `SEED` can start this step.

The [bootstrap command](../../../../src/fpas/compiler/compiler/cli/commands/sdk/bootstrap.fpas) takes the build lock and checks ownership of the platform directory.
It copies Stage 1 to `native/` and builds the runtime and [CUI library](cui-build.md) concurrently.
It builds the Release compiler with the new runtime and validates the executable.
The driver writes the host receipt after it prepares the assets and verifies the inputs again.

The [import collector](../../../../src/fpas/compiler/compiler/cli/shared/sdkimports.fpas) follows unit headers from the compiler and runtime.
It recognizes [built-in units](../../../../src/fpas/compiler/compiler/source/units/builtins.fpas) and FPASM kernels.
If a header or import cannot be resolved, the driver tracks the entire standard library.
See the [import tests](../../../../tests/fpas/compiler/unit/sdkimports.fpas).

## Development build

The [command definitions](../../../../src/fpas/compiler/compiler/cli/commands/sdk/spec.fpas) describe the SDK operations and the `test --all` option.
The [dispatcher](../../../../src/fpas/compiler/compiler/cli/commands/sdk/command.fpas) checks the checkout and locks the build tree for development commands.
[`fpas sdk snapshot NEW_DIRECTORY`](snapshot.md) reads checkout sources without a saved host or build lock.
It generates the current host's Stage 1 sources in a new directory.
The [target paths](../../../../src/fpas/compiler/compiler/cli/commands/sdk/layout.fpas) keep the Release host, development compiler, cache and staged assets separate.

1. The [input check](../../../../src/fpas/compiler/compiler/cli/commands/sdk/inputs.fpas) verifies the Release compiler, runtime and records from the [native driver](build-source.md#build-driver).
   The [file inventory](../../../../src/fpas/compiler/compiler/cli/commands/sdk/inventory.fpas) tracks paths and content digests.
   A change to native sources, build rules or runtime contracts requires a new bootstrap.
2. The [compiler build](../../../../src/fpas/compiler/compiler/cli/commands/sdk/compiler.fpas) uses the saved host and the [compiler project](../../../../src/fpas/compiler/fpas.fpasproj).
   Development builds, guide generation, workspace checks and tests share one project cache.
   A private edit can use `bin/std` when the installed archive matches the host and all source files and manifests match the checkout.
   If a file differs, is missing or is new, the build reads `src/fpas/std`.
   Both test modes can reuse the development compiler. Distribution requires a Release compiler and uses the checkout.
   The driver also optimizes the compiler when it must rebuild the standard library archive.
   The CLI checks the candidate executable and its runtime before publication.
3. The [asset builder](../../../../src/fpas/compiler/compiler/cli/commands/sdk/assets.fpas) reuses compatible guides, CUI and the [standard library archive](unit-objects.md#prebuilt-standard-library-archive).
   A changed unit can use the existing index if its path and declaration still match.
   The compiler checks the cached unit and its imports before use.
4. The [installer](../../../../src/fpas/compiler/compiler/cli/commands/sdk/publication.fpas) saves changed files and the previous SDK manifest in `.bootstrap/install/`.
   It checks the source inventory again before replacing files in `bin/`.
   A failed update restores the previous SDK. The next invocation recovers an interrupted update.
   On Windows, the CLI moves its running image aside before replacing it.
   If `bin/` is missing, use the wrapper to restore it from the saved host.

The [file operations](../../../../src/fpas/compiler/compiler/cli/commands/sdk/storage.fpas) reject redirected output paths.
The [child process runner](../../../../src/fpas/compiler/compiler/cli/commands/sdk/processes.fpas) sends progress and child output to standard error.
Pass `--json` to get one result on standard output.

## Test selection

Run `fpas sdk test --all` to establish a test baseline.
After an edit, run `fpas sdk test` to update the SDK and run the affected tests.
The [test inventory](../../../../src/fpas/compiler/compiler/cli/commands/sdk/testinputs.fpas) includes compiler sources, test fixtures, examples, benchmarks, tools and handbook pages.
The [selector](../../../../src/fpas/compiler/compiler/cli/commands/sdk/selection.fpas) compares these inputs with the last successful run.
A change to a command description selects the CLI help tests.
The [source selector](../../../../src/fpas/compiler/compiler/cli/shared/testsources.fpas) follows active imports from changed FPAS and FPASM files to direct and indirect consumers.
It also recognizes standard unit imports in inline programs and literal fixture paths.
It cannot infer file names that a test constructs at run time.
The [project lookup](../../../../src/fpas/compiler/compiler/cli/commands/sdk/suites.fpas) resolves annotated test units to their workspace projects.
The runner groups affected test files by project and checks affected example, benchmark and tool programs.
See the [selection tests](../../../../tests/fpas/compiler/unit/testsources.fpas).

If the baseline is missing or the selector cannot map a change, the command stops before it runs tests.
Use [`fpas test --filter` or `--affected`](../cli/affected-tests.md#list-and-run-tests) for a focused run without a baseline.
Only `fpas sdk test --all` starts the full SDK suite.

The [test runner](../../../../src/fpas/compiler/compiler/cli/commands/sdk/tests.fpas) starts the [native checks](build-source.md#build-driver) before it checks and tests the workspace.
It selects four FPAS test workers on hosts with fewer than eight logical CPUs, six on hosts with 8 to 15 and eight on larger hosts.
A failed or interrupted full run requires another full run before selection can resume.

## Release and cleanup

Run [`fpas sdk dist`](distribution.md) to verify and package the Release compiler.
It uses separate release outputs and checks both self-builds.
Run `fpas sdk clean` to remove development outputs, caches and test receipts.
The command keeps the Release host, SDK and release archive.

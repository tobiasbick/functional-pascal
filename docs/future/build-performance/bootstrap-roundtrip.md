# Phase 1. Shorten the bootstrap and self-build roundtrip

This phase reduces the edit-build-test cycle when changing the FPAS compiler or standard library.
See [Compiler bootstrap](../../pascal/program-structure/bootstrap.md) for the existing build targets.

## Root causes in the current build graph

1. In [CMakeLists.txt](../../../CMakeLists.txt#L163-L195), `FPAS_STAGE1` depends on every file in `src/fpas/compiler/compiler/*.fpas`.
   Editing a CLI, formatter, docs, refactor, or test-runner unit forces `fpas-bootstrap` to rebuild `stage1` even though [bootstrap.fpas](../../../src/fpas/compiler/bootstrap.fpas) does not import those units.
2. `FPAS_RUNTIME_ARCHIVE` depends on `FPAS_STAGE1`. Every `stage1` rebuild recompiles all 224 runtime units into `<target>.fpar` (~9 s), even when no runtime source changed.
3. [bootstrap.fpas](../../../src/fpas/compiler/bootstrap.fpas#L36-L42) invokes `CompileNativeProgram(..., true)` with `Optimize := true` and without a persistent unit cache (`CheckBuildSources := Driver.CheckWorkspace`).
   Because `fpas-bootstrap` emits unoptimized stack-slot machine code for `stage1`, running full `--release` optimization inside `stage1` takes roughly 47 seconds.
4. `add_custom_target(fpas ALL ...)` has no CMake `OUTPUT` file and invokes [bootstrap.cmake](../../../cmake/bootstrap.cmake#L163-L195) on every build.
   That script unconditionally copies 723 SDK files and regenerates `std.index`, `std.units`, `<target>.fpstd`, `generate-sdk-docs`, and all SDK guides (~34 s) even when `src/fpas/std/` and `docs/` did not change.
5. [verify.cmake](../../../cmake/verify.cmake#L92-L96) forces `--parallel 1` whenever the build directory uses a Visual Studio generator.

## Changes

### 1.1 Narrow `FPAS_STAGE1` dependencies

Split the compiler source glob in [CMakeLists.txt](../../../CMakeLists.txt#L140-L170) into:
- Core bootstrap sources imported by [bootstrap.fpas](../../../src/fpas/compiler/bootstrap.fpas): `analysis.fpas`, `backend/`, `image/`, `lowering/`, `metadata/`, `numerics/`, `output/`, `project/`, `semantic/`, `source/`, `ssa/`, `syntax/`, and `workspace/`.
- CLI-only sources used only by [fpas.fpasproj](../../../src/fpas/compiler/fpas.fpasproj): `cli/`, `analysis/lint/`, `analysis/query/`, and `analysis/stdunits.fpas`.

Depend `FPAS_STAGE1` only on the core bootstrap sources and `fpas-bootstrap`.
Editing a CLI, formatter, debugger, profiler, docs, refactor, or test-runner file then skips both `stage1` and `<target>.fpar`.

### 1.2 Turn SDK publication steps into incremental CMake outputs

Replace the monolithic `bootstrap.cmake` execution inside `add_custom_target(fpas ALL ...)` with explicit `add_custom_command(OUTPUT ...)` rules (or stamp files checked against input hashes):

| Output | Depends on |
| --- | --- |
| `bin/fpas` + `bin/cui` + `bin/LICENSE*` | `${FPAS_COMPILER_EXECUTABLE}`, `cui`, license files |
| `bin/std/std.index` | Copied `std/` manifests and sources |
| `bin/std/std.units` | `bin/std/std.index`, `${FPAS_STD_SOURCES}`, compiler semantic-cache version stamp |
| `bin/std/<target>.fpstd` | `bin/std/std.index`, `${FPAS_STD_SOURCES}`, compiler codegen-version stamp |
| `bin/docs/*.md` | `${FPAS_DOC_GENERATOR}`, guide sources, `docs/pascal/` inputs |

Skip rebuilding `std.units` and `<target>.fpstd` when `src/fpas/std/` is unchanged and the compiler still accepts the existing archive digest (or provide an explicit developer mode flag `-DFPAS_FAST_PUBLISH=ON` that skips rebuilding `std.units` and `.fpstd` until requested).
`std.units` and `<target>.fpstd` embed the compiler executable SHA-256 (`CompilerDigest`).
In development mode, replace `CompilerDigest` in `std.units` and `.fpstd` with an explicit ABI/format version stamp or keep a fast-dev mode that reuses cached unit objects in the project cache while rebuilding `std.units`/`.fpstd` only when `src/fpas/std/` or the compiler ABI changes.
Keep full `CompilerDigest` binding for `DISTRIBUTION` builds and release packages.

### 1.3 Add a fast self-hosted developer build path

Add a developer mode (for example `verify dev` alongside `verify quick` and `verify full`, or a CMake option `-DFPAS_SELF_HOST_DEV=ON`) for daily compiler iteration:

1. Require an existing published `bin/fpas` whose runtime archive and `std/` match the checkout.
2. Build `src/fpas/compiler/fpas.fpasproj` directly with `bin/fpas build --cache-dir .bootstrap/dev-cache` into a staged executable and replace `bin/fpas` atomically.
3. Fall back to the full C bootstrap chain automatically when `bin/fpas` is missing, when `src/bootstrap/` or `src/fpas/runtime/` changed, or when the user runs `verify quick` or `verify full`.

This removes `fpas-bootstrap`, `stage1`, `<target>.fpar`, and `--release` from the inner edit-test loop.
When combined with [Phase 2](unit-objects.md) and [Phase 3](interface-cache.md), rebuilding `bin/fpas` after editing one compiler file drops from ~100 seconds to a few seconds.

### 1.4 Optimize `stage1` and CMake parallelism

- Allow `bootstrap.fpas` to accept a `--dev` flag for non-distribution CMake builds so `stage1` compiles `fpas` without `--release` when `-DFPAS_STAGE2_RELEASE=OFF` is set, or build a fast self-hosted Stage 2 once and reuse it.
- Support `Ninja` in `verify.cmake` when installed on Windows and Linux so C targets compile in parallel instead of `--parallel 1` under Visual Studio.
- Avoid regenerating `<target>.fpar` when `stage1` changed only in non-runtime compiler code, or compare `<target>.fpar` content before updating downstream timestamps.

## Completion check

1. Edit one file in `src/fpas/compiler/compiler/cli/` and rebuild with the developer loop. Verify that `stage1` and `<target>.fpar` do not rebuild and total wall time is under 15 seconds.
2. Edit one file in `src/fpas/compiler/compiler/semantic/` and run the self-hosted dev build. Verify that total wall time matches an incremental `fpas build` of `fpas.fpasproj`.
3. Run `verify full` and `PublishedCompilerReproducesItself` on x86-64 Windows and Linux. Verify byte-identical reproduction of both the runtime archive and `fpas`.

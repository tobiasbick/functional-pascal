# Build performance overhaul

> [!NOTE]
> The project author does not like this overall build-performance approach or its results and is looking for a different solution.

This document summarizes the build-performance investigation, implemented changes (phases 1 through 4 plus follow-ups), measured results, and architectural blockers on Windows x86-64.
For the `.fpunit` and `.fplib` rollout plan and measurements, see [Unified unit package plan](unit-package-plan.md).
Use [Unit format](../../pascal/program-structure/build/unit-format.md), [Unit objects](../../pascal/program-structure/build/unit-objects.md), [Runtime archive](../../pascal/program-structure/build/runtime-archive.md), and [Compiler bootstrap](../../pascal/program-structure/build/bootstrap.md) for the implemented behavior.

## Goals vs. measured outcome (Windows x86-64)

| Workload | Baseline | After changes | Target |
| --- | ---: | ---: | ---: |
| Warm dev `fpas.fpasproj` (526 units, new output) | 16.1 s to 18.6 s | **8.0 s to 11.1 s** (no-op 259 ms) | Under 2.0 s |
| Warm dev `apps/gui-gallery` (294 units, new output) | 15.6 s to 16.1 s | **5.49 s** (no-op 125 ms) | Under 2.0 s |
| Cold dev `fpas.fpasproj` (`--cache-max-mb 0`, unprofiled) | 26.3 s | **17.05 s** (profiled 22.47 s) | Under 8.0 s |
| Cold dev `fpas.fpasproj` (empty `--cache-dir`, writes caches) | — | **33.80 s** (+16.75 s cache writes) | Under 8.0 s |
| Cold dev `apps/gui-gallery` (`--cache-max-mb 0`) | 22.78 s | **12.91 s** (-43.3 percent) | — |
| `fpas check fpas.workspace` (57 projects, uncached / cold cache / warm) | — | **19.66 s / 37.28 s / 281 ms** | — |
| Compiler edit roundtrip (`verify dev` 1-file edit / no-op) | ~90 s to 110 s | **29 s / 0.9 s** (`verify quick` no-op 2.3 s) | Under 15 s |
| `fpas cache show` on 35,656 `.fpobj` files (284.8 MB, warm OS cache) | 2,472 ms | **1,429 ms** (-42.2 percent) | — |

## Implemented phases and changes

| Phase | Status | Summary |
| --- | --- | --- |
| 1. Bootstrap roundtrip | Implemented (Windows verified) | Narrowed `FPAS_STAGE1` inputs in `CMakeLists.txt`, added incremental `bootstrap.cmake` stamps, and added `verify dev` self-hosted loop in `verify` / `verify.cmd` / `cmake/verify.cmake`. |
| 2. Unit-object coverage | Implemented (Windows verified) | Added unit-object v5 relocations (`TargetGlobalData`, `TargetSymbolCache`, `TargetCLibrary`, `TargetRuntimeData`, `TargetExecutionCells`), canonical keys for generics, record members, closures, and nested routines, per-routine `Exclusive.OptimizeSingle`, and pre-lowering skip. Reuse rose to **99.1 percent** (`fpas.fpasproj`) and **99.4 percent** (`gui-gallery`). |
| 3. Split interface cache & lazy runtime archive (superseded by `.fpunit`) | Implemented (Windows verified) | Split `.unit-1` interface and lazy `.body-1` caches (`PayloadVersion 17`, `FPASSTDU4`), declaration-only syntax trees, lazy runtime archive (`FPAS ARC archive 2`), symbol-based declaration lowering, and flat-array unit-object decoding. `read` + `reuse` + `flow` dropped to **1.58 s** (`fpas.fpasproj`) and **0.98 s** (`gui-gallery`). |
| 4. Fast dev backend & allocation reductions | Partially met (Windows verified) | Guarded release-only passes (`VectorLoop.Emit`, `Floats.Pair`, `Exclusive.OptimizeModule`), added `RegAlloc.AllocateFast` with inline frames and per-routine `ArrayInit` + `Exclusive.OptimizeSingle`, direct `Mem.LoadU64`/`StoreU64` scratch access, skipped redundant dev `ModuleVerify.Check`/`CheckOwnership`, cached `PcTable.Mark`, replaced `ArrayList` with flat arrays in `Machine.Select` and `Archive.BuildRoutines`, shared `Ownership.Planner` sites, in-place `ArrayList.Tail` growth, `Format.Integers` small tables, `Wire.Stream` `SingleBytes`, `Model.SetExpression` detach + preallocated `ReferenceTail`, bitmask `Returns.ExitPaths`, `Types.Intern` plain caches, and cache GC throttling (`SweepIntervalSeconds = 3600`, `Cache.DirectoryWritable`). `optimization` + `codegen` dropped **-43.9 percent** (7.98 s to 4.48 s), calls **-27.2 percent**, native allocations **-36.0 percent**; managed allocations fell **-11.2 percent** and ARC share stayed at **16.5 percent**. |
| Directory enumeration metadata | Implemented (Windows verified) | Exposed `Size` and `ModifiedAt` on `Std.Io.Fs.Directory.Entry` directly from `WIN32_FIND_DATAW` (Windows) and `fstatat` (Linux) in `CursorPlatform` / `Cursor` / `Validation`, and switched `Inventory.InspectDirectory` and `SumTreeBytes` to a single streaming pass without per-file `Fs.Stat` on non-`.build` entries. |
| 5. Parallel compilation | Blocked (measured and reverted) | Prototyped in-process Stage B parallelism (`Generate.Generate` and `ObjectBuilder.BuildMany`) through `Code.RunWorkers` wired to `Std.Execution.Tasks.RunBatch`. Reverted due to hard runtime blockers below. |

## Cold dev self-profile comparison (`fpas.fpasproj`)

| Metric | Baseline (25.87 s) | Phase 4 final | Change |
| --- | ---: | ---: | ---: |
| Wall time (sampled) | 26,559.6 ms | **22,467.3 ms** | **-15.4 percent** |
| `parsing` | 2,632.1 ms | 2,679.3 ms | +1.8 percent |
| `semantics` | 7,969.9 ms | 7,817.9 ms | -1.9 percent |
| `loweringSsa` | 6,628.1 ms | 6,837.1 ms | +3.2 percent |
| `optimization` | 1,030.6 ms | 620.8 ms | -39.8 percent |
| `codegen` | 6,954.0 ms | 3,855.2 ms | -44.6 percent |
| `optimization` + `codegen` | 7,984.6 ms | **4,476.0 ms** | **-43.9 percent** |
| `linking` | 40.2 ms | 35.7 ms | -11.2 percent |
| Calls | 94.8 M | **69.0 M** | **-27.2 percent** |
| Managed allocations | 36.4 M | **32.3 M** | **-11.2 percent** |
| Native allocations | 1,159.6 K (543.7 MiB) | **741.8 K (408.2 MiB)** | **-36.0 percent** |
| ARC share | 15.0 percent | 16.5 percent | — |

## Key architectural findings and blockers

1. **Heap-allocated records dominate frontend time and ARC:** FPAS records (`Nodes.Node`, `Model.Expression`, `Tokens.Token`, `Types.TypeInfo`, `Ssa.Instruction`) allocate on the managed heap on every return. Closing the remaining allocation and ARC gap requires value-type / stack-allocated records or arena allocation in the native compiler and runtime.
2. **Global atomic ARC blocks in-process compiler tasks:** Linking `Std.Execution.Tasks` into `bin/fpas.exe` sets `ParallelFlag = 1` globally, forcing atomic `lock xadd` ARC and cancellation polls across single-threaded frontend phases. Cold dev `fpas build --jobs 1` regressed from **22.47 s to 34.23 s (+52.3 percent)** and `fpas check fpas.workspace` regressed from **29.69 s to 63.98 s (+115.5 percent)**. That penalty exceeds the entire 3.86 s `codegen` phase.
3. **Mutable globals block concurrent backend tasks:** Running `--jobs 4` trapped in `Code.CreateWorker` (`code.fpas:436`) with `Concurrent task cannot access a mutable global` on `Code.ActiveProgram`. In addition, `fpas-bootstrap` (C11) lacks `Std.Execution.Native`.
4. **Cold cache-write overhead and Windows multi-process contention (historical baseline before `.fpunit`):** Writing `.unit-1`, `.body-1`, and `.fpobj` caches on an empty `--cache-dir` added **+12.52 s** to `fpas check fpas.fpasproj`, **+16.75 s** to `fpas build fpas.fpasproj`, and **+17.63 s** to `fpas check fpas.workspace`. Running two `fpas` processes concurrently slowed `cold_workspace_check` to **77.55 s** and `cold_fpas_build` to **66.24 s**. Micro-benchmarking 500 x 10 KiB writes on Windows gave `CreateBytes` 172 ms, `ReplaceBytes` 344 ms (includes DACL copy + rename), and `WriteBytes` 63 ms new / 46 ms overwrite.
5. **`Exclusive.OptimizeSingle` share barrier fix:** An earlier `HasUpdate` early exit skipped routines that snapshot tracked aggregates without mutating them (such as `Scope.SuspendFrameScope`), omitting `Op.Share` and causing a dev-built compiler `FP9001` in `simplify.fpas:230`. Removing `HasUpdate` fixed the defect.

## Verification status

Verified on Windows x86-64 (`bin/fpas.exe` SHA-256 `9f9240fa2ea905bb46bc9ee178f824521c1691c66ca4b3c7c09a2274c7a73cf1`):
- `verify.cmd quick`: passed (57/57 workspace checks).
- Dev-built `fpas-dev.exe` self-compiling `src/fpas/compiler/fpas.fpasproj`: passed (`exit 0`).
- `PublishedCompilerReproducesItself`: passed (35,062 ms, byte-identical).
- `Cache` (38/38), `Ssa` (135/135), `Lint`, `text-tests` (48/48), `mvu-tests` (25/25), `window-tests` (3/3), `ctest -R distribution` (3/3), `tests/fpas/std/io/fs/filesystem.fpas`, `ExecutesDeepMutualTailCalls`, `LargeLiveHeapUsesBoundedBatches`, `TaskFailureReportsTheCallAcrossTemporaryRoots`, `VectorLoops`, and `Float64PairsUsePackedOperationsAndPreserveTrapLocations`: all passed.
- Linux x86-64 verification (including the Linux `fstatat` path in `CursorPlatform.WriteMetadata` and `PublishedCompilerReproducesItself`) remains open.

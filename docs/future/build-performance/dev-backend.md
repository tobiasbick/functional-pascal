# Phase 4. Fast development backend and allocation reduction

This phase speeds up cold development builds and large-edit rebuilds where many units must compile from source.
See [Native backend](../../pascal/program-structure/native-backend.md) for the current x86-64 pipeline.

## Root causes measured in cold dev builds

In the sampled profile of a cold dev build of `fpas.fpasproj` (`25.87 s` wall):

1. **Release-only work runs in dev builds:**
   - [Machine.Emit.Routine](../../../src/fpas/compiler/compiler/backend/x64/machine/emit.fpas#L121) calls `VectorLoop.Emit(F, Graph, B)` on every basic block even when `not Prog.Optimize` (`VectorLoop.Analyze` took 94 ms self time in a dev build).
   - [Generate.Generate](../../../src/fpas/compiler/compiler/backend/x64/generate.fpas#L583) runs whole-program `Exclusive.OptimizeModule(Prog, FinalGraphs)` even when `FastDev` is true (`Exclusive.Rewrite` took 342 ms inclusive).
   - `ModuleVerify.Check` and `SsaVerify.CheckOwnership` verify every routine on every build (`Ownership.Check.Operation` alone took 557 ms inclusive).
2. **Heavy per-routine compilation in dev mode:**
   - `Ssa.Build.Construct` takes 1,039 ms inclusive.
   - `Ssa.Allocation.RegAlloc.Allocate` takes 1,026 ms inclusive.
   - `Ssa.Ownership.Planner` takes 735 ms inclusive.
   - `Machine.Select` and `Machine.Emit` build an intermediate machine-IR graph (`1,958 ms` inclusive) before encoding bytes.
3. **High heap and ARC churn:**
   - One cold self-build allocates **4.68 GB** across **35.5 million** objects, spending **3.87 s (15.0 percent)** inside ARC (`0` objects reused).
   - Hot allocators include `LinkedHashMap` bucket tables (`264 ms`), `ArrayList.Append` (`254 ms`), `Wire.Stream` small byte arrays (`ReadNumber`/`ReadNumbers`/`Append`), `Ownership.Planner` per-instruction arrays (`132 ms`), and `Archive.BuildRoutines` (`285 ms`).

## Changes

### 4.1 Skip release-only passes in development builds

Immediate low-risk wins in development mode (`not Prog.Optimize`):

1. Guard `VectorLoop.Emit` and `Floats.Pair` in [emit.fpas](../../../src/fpas/compiler/compiler/backend/x64/machine/emit.fpas#L121-L162) with `Prog.Optimize`.
2. Guard `Exclusive.OptimizeModule` in [generate.fpas](../../../src/fpas/compiler/compiler/backend/x64/generate.fpas#L574-L585) with `not FastDev` (keeping `ArrayInit` optional or release-only if profiling confirms it adds compile time without helping dev runtimes).
3. Keep `ModuleVerify.Check` and `SsaVerify.CheckOwnership` active in `--release`, compiler test suites, and when `--verify-ir` is passed; evaluate skipping redundant re-verification in normal user dev builds once lowering invariants are covered by tests.

### 4.2 Fast development register and frame allocator

Add a fast allocation path in [Frames.Layout](../../../src/fpas/compiler/compiler/backend/x64/frames/layout.fpas) for `not Prog.Optimize`:

- Skip full iterative liveness fixpoint and linear-scan interval splitting (`RegAlloc.Allocate`).
- Assign each SSA value directly to a frame slot (or use a single-pass block-local register cache for transient values) and use the routine's permanent reference bitmap instead of computing per-call stack maps.
- Measure both compile-time reduction and dev-mode runtime impact on `fpas test` to ensure test suites do not regress noticeably while dev compile time drops sharply.

### 4.3 Reduce compiler heap and ARC churn

Target the top allocation sites identified by `fpas profile self --sample`:

1. **Reusable raw/flat buffers in `Wire.Stream`:**
   - Replace per-call `[byte]` array allocations in [stream.fpas](../../../src/fpas/compiler/compiler/source/wire/stream.fpas#L93-L133) (`Number`, `Flag`, `Wide`) with writes into a single growable `ArrayList` or raw byte buffer (matching [Backend.Code.Buffer](../../../src/fpas/compiler/compiler/backend/code/buffer.fpas)).
   - Replace recursive `JoinChunks` copying with one pre-sized byte buffer copy.
2. **Pre-sized and reused scratch storage in SSA passes:**
   - Reuse one thread-local `Ssa.Scratch` arena across routines in a build instead of allocating and freeing 1.13 million native buffers per build.
   - Inline or flatten `Ssa.Scratch.GetIdx` and `Ssa.Scratch.SetIdx` (321 ms combined self time in the baseline) and `Ownership.Planner` per-block state arrays.
3. **Avoid quadratic or oversized `LinkedHashMap` allocations:**
   - Pre-size `LinkedHashMap` tables when the expected count is known (`BuildRegistry`, `NameCounts`, `PrefixMap`, `TypeKeyCache`).
   - Use integer-indexed arrays instead of `dict of int64 to ...` where dense IDs (`UnitId`, `SymbolId`, `RoutineIndex`, `BlockId`) are already bounded.
4. **Release-build compiler inlining of hot compiler helpers:**
   - Profile why `Ssa.Scratch.GetIdx`, `Code.HasFailed`, and `Code.Here` are not inlined into their callers in the published `--release` compiler and adjust inlining budgets or module layout if profitable.

## Completion check

1. Run `bin/fpas profile self --sample src/fpas/compiler/fpas.fpasproj` before and after each sub-step.
2. Verify that cold dev `codegen` + `optimization` drops from 8.08 seconds to under 4.0 seconds.
3. Verify that total managed allocations drop by at least 40 percent and ARC wall-time share drops below 8 percent.
4. Verify that `fpas test fpas.workspace` wall time does not regress and all ARC stress tests pass with zero leaked bytes.

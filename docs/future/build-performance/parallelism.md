# Phase 5. Parallelize independent compilation stages

This phase uses multiple CPU cores during compilation while preserving deterministic, byte-identical output.
The baseline profile shows `0 tasks` across all compilation phases, leaving modern multi-core CPUs idle on one core.

## Parallelizable stages

| Stage | Baseline time (cold `fpas.fpasproj`) | Unit of parallelism | Determinism constraint |
| --- | ---: | --- | --- |
| Source read, SHA-256 hash, directive scan, and parse | 2.59 s (`parsing`) + 2.06 s (`read` warm) | Independent source files in discovered batches | Merge `SyntaxFile` entries into `Snapshot.Sources` in deterministic discovery order. |
| Semantic body checking (`CheckBody`) | Part of 7.77 s (`semantics`) | Units in the same dependency layer (after signatures of imports are resolved) | Assign symbol IDs and interned type IDs per unit, then merge in `State.UnitOrder`. |
| Unit-object compilation (`.fpobj` / `.fpstd`) | Part of 7.02 s (`codegen`) | Independent units or routines in `ObjectBuilder.BuildMany` | Emit each routine into a worker-local byte buffer; sort bundles and routines in deterministic order. |
| Per-routine x86-64 code generation (`EmitGraph`) | 7.02 s (`codegen`) | Independent reachable routines in `Generate.Generate` | Emit machine code and local fixups into per-routine buffers; concatenate into `Code.Output` in routine-index order and resolve fixups sequentially. |

Linking (`38 ms`) stays sequential because it is already less than 0.2 percent of build time.

## Architectural prerequisites

### 5.1 Remove global mutable state from parallel stages

Several compiler subsystems store active state in unit-level `var` bindings (for example `Compiler.Backend.X64.Object.Link`, `Compiler.Lowering.*`, `Compiler.Source.Diagnostics.Origin`, and `Compiler.Source.Files.Fingerprints`).
Parallel workers must not share mutable globals.

Before parallelizing a stage:
1. Move that stage's per-unit or per-routine state into an explicit value or `var` context record passed down the call chain.
2. Keep shared read-only inputs (`Program.Module`, `Workspace.Snapshot`, interface tables) immutable during the worker batch.
3. Return each worker's output (parsed `SyntaxFile`, compiled `RoutineBytes` + local fixups, or `UnitObject.Bundle`) as a result value and merge on the coordinator thread in deterministic order.

### 5.2 Start with the two highest-ROI, lowest-risk stages

1. **Stage A: Parallel file read, digest, and parse (`Compiler.Workspace.Files` + `Compiler.Syntax.Parser`).**
   - Once project manifests expand their file lists, read, hash, scan, and parse files concurrently with bounded worker tasks (`Std.Execution`).
   - Scanner and parser already operate on one document at a time with minimal shared state.
2. **Stage B: Parallel per-routine code generation (`Compiler.Backend.X64.Generate` + `Object.Builder`).**
   - After `Optimize` produces `FinalGraphs`, each routine's `Ownership.Build`, `Frame.Prepare`, `SelectMachine.Select`, and `MachineEmit.Routine` depends only on the read-only `Program.Module` and its own `Ssa.Graph`.
   - Each worker emits into its own `Code.Buffer` and local fixup list.
   - The coordinator concatenates routine buffers in exact `Index` order, adjusts fixup offsets by each routine's base offset, and runs the fast sequential linker (`38 ms`).
   - This accelerates both cold dev builds, `--release` builds, and `fpas runtime std-archive`.

### 5.3 Follow-on stage: Parallel semantic body checking

After [Phase 3](interface-cache.md) splits unit interfaces from bodies:
1. Resolve interfaces and signatures sequentially in topological order (fast, small data).
2. Partition units by topological depth so units in the same level have no dependencies on each other.
3. Check bodies in parallel using read-only imported interfaces and unit-local expression/symbol tables, then merge diagnostics and unit results in `State.UnitOrder`.

### 5.4 Worker count and CLI control

- Default worker count to available CPU cores capped at a sensible limit (matching `fpas test --jobs` logic in [jobs.fpas](../../../src/fpas/compiler/compiler/cli/test/jobs.fpas)).
- Honor `--jobs N` (with `--jobs 1` for deterministic single-thread profiling and debugging).
- Skip spawning workers when the batch is smaller than a minimum threshold (for example fewer than 4 files or 16 routines) so small builds like `hello.fpas` pay zero scheduling overhead.

## Completion check

1. Build `fpas.fpasproj` with `--jobs 1` and with default multi-core jobs in both dev and `--release` modes. Verify identical executable bytes (`compare_files`) between single-threaded and multi-threaded runs.
2. Run `PublishedCompilerReproducesItself` on x86-64 Windows and Linux.
3. Verify cold dev build of `fpas.fpasproj` drops under 8 seconds and `fpas runtime std-archive` speeds up proportionally on multi-core hosts.
4. Run ARC leak and concurrency stress tests to confirm zero leaked managed bytes across worker tasks.

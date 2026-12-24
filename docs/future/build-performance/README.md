# Build performance overhaul

This proposal covers compiler and bootstrap build speed for native FPAS projects and the FPAS compiler itself.
All phases are open. Use [Unit objects](../../pascal/program-structure/unit-objects.md) and [Compiler bootstrap](../../pascal/program-structure/bootstrap.md) for the implemented behavior.

## Goal

Cut warm development rebuilds of large FPAS projects from 16 seconds to under 2 seconds.
Cut the compiler self-build roundtrip from roughly 100 seconds to under 15 seconds.
Keep `--release` optimization quality, runtime safety checks, and byte-identical self-host reproducibility intact.

| Problem area | Baseline measurement | Target after overhaul |
| --- | --- | --- |
| Warm dev build of `fpas.fpasproj` (526 units, new output) | 16.1 s to 18.6 s | Under 2.0 s |
| Warm dev build of `apps/gui-gallery` (294 units, new output) | 15.6 s | Under 2.0 s |
| Cold dev build of `fpas.fpasproj` (112,729 lines) | 25.9 s to 26.3 s | Under 8.0 s |
| Compiler edit roundtrip (`verify quick` / `cmake --build`) | Roughly 90 s to 110 s | Under 15 s |

## Why separate-compilation compilers are faster

Separate-compilation Pascal compilers such as Free Pascal read only a compact unit interface file (`.ppu`) for each unchanged unit and link its prebuilt object file (`.o`).
Native FPAS builds still execute a whole-program pipeline on every build that emits an executable:

- Every warm build reads all source files, re-parses headers, decodes every syntax tree, and deserializes every checked unit body (`RestoreBody`).
- Every warm build lowers all reachable routines from syntax trees to SSA and verifies them in `ModuleVerify`, then discards those SSA graphs when a cached `.fpobj` or `.fpstd` bundle matches.
- Unit-object eligibility rejects any routine that accesses a global, calls C or a host import, or calls a generic specialization or closure. Only 24 percent of application and standard-library routines in `gui-gallery` and 46 percent in `fpas.fpasproj` reuse cached machine code.
- Development builds still run SSA construction, ownership planning, full linear-scan register allocation, whole-program `Exclusive.OptimizeModule`, and `VectorLoop.Emit`.
- The compiler allocates 4.68 GB across 35.5 million heap objects during one cold self-build (15 percent of wall time in ARC) and runs single-threaded (`0` tasks).
- Rebuilding the compiler through CMake cascades through `fpas-bootstrap`, an unoptimized `stage1`, the runtime archive, a full `--release` build without caches, and unconditional SDK bundle regeneration.

See [baseline measurements](measurements.md) for the complete phase tables and profiler outputs.

## Work order

| Phase | Deliverable | Completion check |
| --- | --- | --- |
| 1 | [Bootstrap and self-build roundtrip](bootstrap-roundtrip.md) | Editing one CLI compiler unit rebuilds `bin/fpas` in under 15 seconds without rebuilding `stage1`, `fpar`, or unchanged `std` artifacts. |
| 2 | [Unit-object coverage and pre-lowering skip](unit-objects.md) | Warm dev builds reuse at least 90 percent of non-runtime routines in `fpas.fpasproj` and `gui-gallery` and skip SSA lowering for reused routines. |
| 3 | [Split interface and body cache plus lazy runtime archive](interface-cache.md) | Warm dev builds load only unit interfaces for cached units and finish `fpas.fpasproj` and `gui-gallery` in under 3 seconds. |
| 4 | [Fast development backend and allocation reduction](dev-backend.md) | Cold dev builds of `fpas.fpasproj` skip release-only backend work, reduce ARC time below 8 percent, and run at least 2x faster. |
| 5 | [Parallel compilation stages](parallelism.md) | Parsing, unit checking, and machine code emission scale across CPU cores while keeping byte-identical output for `PublishedCompilerReproducesItself`. |

Start each phase by repeating the [reference workloads](measurements.md#reference-workloads) and recording before-and-after numbers in `.temp-data/`.

## Rules for each phase

1. Preserve language semantics, diagnostics, ARC safety, and stack-trace accuracy across development and release builds.
2. Keep `PublishedCompilerReproducesItself` passing byte for byte on x86-64 Windows and x86-64 Linux.
3. Require no FPAS syntax changes and add no third-party DLL without explicit approval.
4. Keep `--release` whole-program optimization intact; fast paths apply only to development builds unless a change improves both modes without regressing runtime performance.
5. Update cache format versions whenever a binary wire layout changes so older cache files invalidate cleanly.
6. Run [bootstrap verification](../../pascal/program-structure/bootstrap.md#verify-a-change) after every phase.

## Open decisions

- Decide whether the default developer self-build target produces an uncached dev `fpas` or a two-step release `fpas` when benchmarking compiler changes.
- Decide whether `ModuleVerify.Check` stays enabled by default in development builds or moves behind `--verify-ir` outside compiler tests.
- Decide whether cross-unit generic specializations live in the instantiating unit's `.fpobj` or in a shared specialization cache keyed by canonical type keys.

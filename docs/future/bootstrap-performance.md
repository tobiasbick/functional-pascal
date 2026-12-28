# Bootstrap performance and code size

Reduce the time for a [full bootstrap](../pascal/program-structure/build/bootstrap.md) from empty outputs to less than 120 s.
Track the amount of first-party code that the bootstrap needs. Start with array copies in Stage 1.
Keep the existing FPAS syntax and the C11 toolchain.

See [array updates in the C bootstrap compiler](../pascal/program-structure/build/bootstrap-arrays.md) for the implementation, tests and measurements.

## Current build

The [C bootstrap](../../CMakeLists.txt) builds [Stage 1](../../src/fpas/compiler/bootstrap.fpas).
Stage 1 then builds the target runtime archive and the optimized compiler.
The [runtime archive writer](../../src/fpas/compiler/compiler/source/files/runtimearchive.fpas) combines the payload and checksum with one array concatenation.
The C compiler can [update a private result buffer in place](../pascal/program-structure/build/bootstrap-arrays.md#buffer-ownership).

The optimized compiler builds the [standard library archive](../pascal/program-structure/build/unit-format.md#standard-library-build).
One semantic check supplies the interface data, deferred bodies and native code.
Measure this step separately from the Stage 1 invocations.

## 1. Establish a baseline

1. Use isolated checkouts under `.temp-data/` on native Windows and on the Linux filesystem in WSL.
2. Record the revision, toolchain, job count and machine load. Start each run with empty build and SDK outputs.
3. Time the complete `bootstrap` command. Record CUI, C compilation, runtime export to C and Stage 1 generation separately.
4. Time each Stage 1 invocation, the standard library build and SDK publication. Account for overlapping work.
5. In a separate diagnostic run, count array replacements, bytes copied and allocations during archive encoding. Record peak memory.
6. Double the payload size in a focused FPAS benchmark. Compare one chunk, two chunks and many small chunks.
7. Alternate at least three uninstrumented runs per version on each platform. Report the median and range.

## 2. Measure the remaining wire costs

Use the [wire benchmark](../pascal/program-structure/cli/benchmarks.md#workloads) to measure small writes and repeated strings.
Keep the [byte stream tests](../../tests/fpas/compiler/unit/byteblocks.fpas) and the [unit package tests](../../tests/fpas/compiler/unit/fpunit.fpas) in the comparison.
Check sizes immediately below, at and above the flush threshold in the [writer](../../src/fpas/compiler/compiler/source/wire/stream.fpas).

Compare the indexed join with a single allocation and one bulk copy per chunk if FPAS supports the operation.
Check that a retained writer snapshot keeps its bytes.
Compare the encoded bytes and measure both Stage 1 and the published compiler.

## 3. Evaluate a smaller bootstrap

The [native build](../../cmake/native.cmake) uses a [runtime exporter](../../src/bootstrap/output/runtime_driver.c) to translate FPAS runtime routines to C.
The host C compiler optimizes these routines for Stage 1. Stage 1 builds the separate SDK runtime archive from FPAS source.

Investigate whether the bootstrap x64 backend can emit the Stage 1 runtime directly.
List missing runtime operations, callbacks, imports, startup code and platform support for Windows and Linux.
Compare the exporter and build rules that could disappear with the C code required to replace them.
Count first-party C, FPAS and CMake lines separately. Exclude generated files and vendored code.

Proceed only if the change reduces maintenance work and preserves full bootstrap performance.
A slower Stage 1 runtime can outweigh the time saved during C compilation.
Keep the C backend focused on operations that the compiler, runtime and their dependencies need.

## Acceptance checks

- Report total time, time per step, copy volume, peak memory and net source changes for each experiment.
- Keep whole-program Release optimization. Verify that the published compiler reproduces the runtime archive and compiler byte for byte on each platform.
- Run the [bootstrap tests](../pascal/program-structure/build/bootstrap.md#verification-entry-points), `test --all` and [distribution verification](../pascal/program-structure/build/distribution.md#verification) on both platforms.
- Record the remaining gap to the 120 s target. Select further work from the measured costs.

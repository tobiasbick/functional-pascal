# Bootstrap performance and code size

Reduce the time for a [full bootstrap](../pascal/program-structure/build/bootstrap.md) from empty outputs to less than 120 s.
Track the amount of first-party code that the bootstrap needs. Start with array copies in Stage 1.
Keep the existing FPAS syntax and the C11 toolchain.

See [array updates in the C bootstrap compiler](../pascal/program-structure/build/bootstrap-arrays.md) for the implementation, tests and measurements.

## Evidence and open questions

One forced Windows bootstrap in a configured tree took 499 s under load.
The `fpas-host` target took 442 s. The standard library took 54 s.
The host time includes CUI, the C tools, Stage 1, the runtime archive and the Release compiler.
The log gives no separate time for these steps. See the [build budgets](build-performance.md#command-budgets) for context.

The [C bootstrap](../../CMakeLists.txt) builds [Stage 1](../../src/fpas/compiler/bootstrap.fpas).
Stage 1 then builds the target runtime archive and the optimized compiler.
The speed of the code that the C bootstrap emits affects both steps.

The archive writer has a quadratic copy path in Stage 1.

1. [Encode](../../src/fpas/compiler/compiler/source/files/runtimearchive.fpas) finishes the payload, adds an eight-byte checksum field and finishes the file.
2. For multiple chunks, [JoinChunks](../../src/fpas/compiler/compiler/source/wire/stream.fpas) allocates the result and assigns each byte separately.
3. [Assignment lowering](../../src/bootstrap/lowering/place.c) emits `FPAS_OP_REPLACE_INDEX` for each indexed assignment.
4. The [x64 emitter](../../src/bootstrap/codegen/x64/system.c) calls `fpn_array_replace` for arrays.
5. The [runtime entry](../../src/fpas/runtime/native/runtime/abi/values.fpas) calls [Replace](../../src/fpas/runtime/native/runtime/aggregates.fpas), which copies the entire array for each write.

For a payload of `n` bytes, the two multi-chunk joins copy approximately `n² + (n + 8)²` bytes.
At 1,000,000 bytes, that gives about 2 TB of logical copies.
This estimate excludes allocation and other compiler work. Measure the actual copy volume and elapsed time before attributing the build time to this path.

## 1. Establish a baseline

1. Use isolated checkouts under `.temp-data/` on native Windows and on the Linux filesystem in WSL.
2. Record the revision, toolchain, job count and machine load. Start each run with empty build and SDK outputs.
3. Time the complete `bootstrap` command. Record CUI, C compilation, runtime export to C and Stage 1 generation separately.
4. Time each Stage 1 invocation, the standard library build and SDK publication. Account for overlapping work.
5. In a separate diagnostic run, count array replacements, bytes copied and allocations during archive encoding. Record peak memory.
6. Double the payload size in a focused FPAS benchmark. Compare one chunk, two chunks and many small chunks.
7. Alternate at least three uninstrumented runs per version on each platform. Report the median and range.

## 2. Remove repeated copies in FPAS

First try the smallest change that preserves the archive format.

1. Use [RawWire.I64](../../src/fpas/compiler/compiler/source/wire.fpas) and one array concatenation to prefix the checksum to the payload.
2. Replace the byte loop in `JoinChunks` with balanced pairwise concatenation of adjacent chunks. Preserve the empty and single-chunk cases.
3. Compare this approach with a single allocation and one bulk copy per chunk if the available FPAS operations permit it.
4. Check empty input, uneven chunks and sizes of 4095, 4096 and 4097 bytes around the writer's flush threshold.
5. Compare the encoded bytes with the baseline. Measure both Stage 1 and the published compiler.

Balanced concatenation needs at most one copy of each byte per merge level.
Keep the simplest implementation that removes quadratic growth without slowing the published compiler.

## 3. Evaluate direct array and record updates

Profile Stage 1 again. If replacements still account for substantial time, start with a fresh local array whose old value has no other users.

- Use the [FPAS backend](../../src/fpas/compiler/compiler/backend/x64/machine/updates.fpas) and [runtime updates](../../src/fpas/runtime/native/runtime/updates.fpas) as references.
- Prove that the assignment consumes the old value. Preserve live aliases, borrows, runtime overrides and bounds checks.
- Keep the copy path whenever the proof fails. A shared array must retain its old contents through every other binding.
- Test repeated writes, retained snapshots, nested fields, reference elements and invalid indices with both compilers.
- Evaluate record updates separately. Count added C code and remove any FPAS workarounds that the new code makes redundant.

## 4. Evaluate a smaller bootstrap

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

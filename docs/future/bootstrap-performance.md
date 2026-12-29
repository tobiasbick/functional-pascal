# Bootstrap performance and code size

Use [fpas.fpas](../../src/fpas/compiler/fpas.fpas) as the only compiler entry point.
Keep the C11 bootstrap compiler and the existing FPAS syntax.
Extend C code generation only where the compiler, runtime or their dependencies require it.
Measure the change against the [full bootstrap](../pascal/program-structure/build/bootstrap.md) target of less than 120 s from empty outputs.

## Build sequence

| Step | Current build | Proposed build |
| --- | --- | --- |
| Generate Stage 1 | The C compiler builds [bootstrap.fpas](../../src/fpas/compiler/bootstrap.fpas). | The C compiler builds the full CLI from `fpas.fpas`. |
| Build the target runtime archive | Stage 1 accepts a private `--runtime` argument. | Stage 1 runs `runtime build --force`. |
| Build Stage 2 | Stage 1 accepts positional paths for the project, output, standard library and archive. | Stage 1 runs `build --release` on [fpas.fpasproj](../../src/fpas/compiler/fpas.fpasproj). |
| Publish the SDK | The optimized compiler builds the [standard library archive](../pascal/program-structure/build/unit-format.md#standard-library-build). | Keep this step and publish only Stage 2. |

Before phase 1, save the baseline described in phase 5.
Use the [previous measurements](../pascal/program-structure/build/bootstrap-arrays.md#full-bootstrap-times) to identify costs that need separate timings.
The change removes a separate program entry point. It retains both compiler stages.

## 1. Share native standard library bindings

Trace the imports of the full CLI on Windows and Linux.
Compare the [C prelude](../../src/bootstrap/prelude.c) and [name resolution](../../src/bootstrap/lowering/reference.c) with the [FPAS built-in units](../../src/fpas/compiler/compiler/source/units/builtins.fpas).
The C prelude registers four file operations. The full CLI also uses console, process and pipe operations.

1. Map each required FPAS member to its host operation or existing compiler instruction.
2. Share operation names, parameter modes, result types and release operations wherever both compilers need the same data.
3. Check each mapping against the [host catalog](../../src/bootstrap/support/host/catalog_shapes.h) and the [runtime dispatcher](../../src/fpas/runtime/native/runtime/host.fpas).
4. Keep these definitions available to the first C build without an installed FPAS SDK.

## 2. Complete C support for the CLI

Source inspection identified these gaps. Confirm them with small programs and record any additional failures during phase 3.

| Dependency | Required work |
| --- | --- |
| `Std.Console.Native` | Resolve console output, error output, terminal input and terminal handles. |
| `Std.Process` and `Std.Process.Native` | Bind `ExecutablePath`, `Environment`, `SetExitCode`, clocks, child processes, events and signals. |
| `Std.Io.Fs` and `Std.Io.Fs.Native` | Load the [FPAS file system unit](../../src/fpas/std/io/fs.fpas). Bind native metadata, directory, file, lock, stream and digest operations. |
| `Std.Io.Pipes.Native` | Bind pipe creation, connection, sharing, I/O and cleanup. |
| Host resources | Match [FPAS type mappings](../../src/fpas/compiler/compiler/lowering/types.fpas). Check borrowed handles and release owned handles once on success and failure. |
| `Std.Bytes.Scan` | Use the [portable implementation](../../src/fpas/std/bytes/scan/portable.fpas) for Stage 1. Keep the [FPASM kernel](../../src/fpas/std/bytes/scan.fpasm) for the optimized compiler. |

Check the scan calls in [streams](../../src/fpas/std/io/streams.fpas), [browse](../../src/fpas/compiler/compiler/cli/commands/browse/command.fpas) and [search](../../src/fpas/compiler/compiler/cli/commands/browse/search.fpas).
Both stages target x86-64, so an architecture check alone cannot select the portable unit.
Keep the [C unit resolver](../../src/bootstrap/frontend/unit.c) diagnostic for other unsupported FPASM imports.
Compare both scan implementations on empty inputs, end offsets and matches across vector boundaries.

## 3. Build the full CLI with the C compiler

1. Build `fpas-bootstrap` from source in an isolated build tree with no installed SDK or prebuilt archives.
2. Pass `src/fpas/compiler/fpas.fpas` and `--std-root src/fpas/std` to `fpas-bootstrap`. Write Stage 1 to its own directory.
3. Verify `--version`, `--help`, diagnostics and exit codes. Add a regression test for each new compiler failure.
4. Follow the [release verification procedure](../../cmake/build/release.cmake). Copy runtime sources into `runtime/` beside Stage 1.
5. Select the checkout's standard library explicitly. Clear inherited SDK root overrides and isolate all caches.
6. Run `runtime build --force` with Stage 1. Check that the [CLI](../../src/fpas/compiler/compiler/cli/shared/toolchain.fpas) selects the new sibling archive.
7. From the repository root, run Stage 1 with `build --release` and the relative project path `src/fpas/compiler/fpas.fpasproj`.
8. Use Stage 2 to rebuild the archive and compiler. Compare both files byte for byte with the corresponding Stage 1 outputs.

The C compiler only needs to read the program source and its imports. Stage 1 reads the project manifest.
Complete this sequence on both platforms before removing the existing entry point.

## 4. Remove the separate bootstrap program

- Replace the private Stage 1 commands and source exclusions in [CMake](../../CMakeLists.txt) with the verified sequence.
- Track the full CLI dependencies, including the portable scan unit. Preserve the FPASM dependencies of the Release build.
- Remove `bootstrap.fpas` and [bootstrap.fpasproj](../../src/fpas/compiler/bootstrap.fpasproj) from the source tree and [workspace](../../fpas.workspace).
- Update the [build input keys](../../cmake/build/inputs.cmake). Verify that ordinary compiler edits still reuse the stable Release host.
- Update the [C compiler help](../../src/bootstrap/main.c), handbook, source links and this plan. Remove references to the deleted files.
- Verify that a failed build leaves the published SDK intact.

## 5. Compare time, memory and code size

1. Use isolated checkouts under `.temp-data/` on native Windows and on the Linux filesystem in WSL.
2. Record the revision, toolchain, job count and machine load. Start each run with empty build and SDK outputs.
3. Alternate at least three uninstrumented runs per version and platform. Report the median and range for the complete `bootstrap` command.
4. Time configuration, CUI, runtime export, C compilation, Stage 1 generation, archive creation, Stage 2 compilation, standard library and SDK publication separately.
5. Account for overlapping work. Record peak memory and measure allocations and copy volume in separate diagnostic runs.
6. Count added and removed first-party C, FPAS and CMake lines separately. Exclude generated files and vendored code.
7. Report whether the shared bindings offset the extra C support. Record the gap to the 120 s target.

If archive encoding remains expensive, use the [wire benchmark](../pascal/program-structure/cli/benchmarks.md#workloads) to isolate small writes and repeated strings.
Compare indexed writes with bulk copies as the payload doubles.
Check the [writer](../../src/fpas/compiler/compiler/source/wire/stream.fpas) at and around its flush threshold.
Keep the [byte stream tests](../../tests/fpas/compiler/unit/byteblocks.fpas) and [unit package tests](../../tests/fpas/compiler/unit/fpunit.fpas) in the comparison.
Verify that retained snapshots and encoded bytes remain unchanged.

## 6. Evaluate direct generation of the Stage 1 runtime

The [native build](../../cmake/native.cmake) uses a [runtime exporter](../../src/bootstrap/output/runtime_driver.c) to translate FPAS runtime routines to C.
The host C compiler optimizes these routines for Stage 1. Stage 1 builds the separate SDK runtime archive from FPAS source.

Keep the exporter through phase 5. Evaluate its removal in a separate experiment.
Start with the [runtime operations that need the bundled image](../../src/bootstrap/codegen/x64/memory.c).
List missing runtime operations, callbacks, imports, startup code and platform support for Windows and Linux.
Compare the exporter and build rules that could disappear with the C code required to replace them.

Proceed only if the change reduces maintenance work and preserves full bootstrap performance.
A slower Stage 1 runtime can outweigh the time saved during C compilation.
Keep the C backend focused on operations that the compiler, runtime and their dependencies need.

## Acceptance checks

- Build from empty outputs with the C11 toolchain on Windows and Linux. Use the same FPAS entry point for both stages.
- Keep whole-program Release optimization. Verify that the published compiler reproduces the runtime archive and compiler byte for byte on each platform.
- Run the [bootstrap tests](../pascal/program-structure/build/bootstrap.md#verification-entry-points), `test --all` and [distribution verification](../pascal/program-structure/build/distribution.md#verification) on both platforms.
- Report the phase 5 comparison separately from any change to the runtime exporter.

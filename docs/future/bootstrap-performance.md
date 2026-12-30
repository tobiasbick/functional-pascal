# Bootstrap performance and code size

Separate the full bootstrap from everyday compiler builds first.
Then use [fpas.fpas](../../src/fpas/compiler/fpas.fpas) as the only compiler entry point.
Keep the C11 bootstrap compiler. Its parser must accept the full [FPAS grammar](../specs/grammar.ebnf) for `source_file`.
Extend C code generation only where the compiler, runtime or their dependencies require it.
Keep the separate `kernel_file` grammar, FPASM checks and kernel code generation in the [FPAS compiler](../pascal/program-structure/compiler/fpasm.md#compiler-sources).
Measure the change against the [full bootstrap](../pascal/program-structure/build/bootstrap.md) target of less than 120 s from empty outputs.

## 1. Separate bootstrap and development builds

The [PowerShell](../../build.ps1) and [shell](../../build.sh) scripts both run the [CMake driver](../../cmake/build.cmake).
The [host selection](../../cmake/build/host.cmake) already reuses a compatible Release compiler for ordinary edits.
Keep that host and move development builds to the FPAS CLI before changing Stage 1.

Before splitting the commands, record the [edit and test times](build-performance.md#paired-edit-times) and the phase 6 bootstrap baseline.

| Windows PowerShell | Linux or WSL | Proposed behavior | CMake |
| --- | --- | --- | --- |
| `.\bootstrap.ps1` | `./bootstrap.sh` | Build the C compiler, CUI, both FPAS stages, runtime and complete SDK from source. | Required |
| `.\build.ps1` | `./build.sh` | Use the saved host to rebuild the FPAS compiler incrementally. | None |
| `.\build.ps1 test` | `./build.sh test` | Run affected tests with the development compiler. | Only for native checks |
| `.\build.ps1 test --all` | `./build.sh test --all` | Run the full suite, including native fixtures and C tests. | For native prerequisites and CTest |
| `.\build.ps1 dist` | `./build.sh dist` | Verify both self-builds and package the Release SDK. | For native prerequisites as needed |
| `.\build.ps1 clean` | `./build.sh clean` | Remove development outputs and caches. Preserve the stable host. | None |

### Development build

1. Replace the `bootstrap` subcommand with the dedicated scripts. Keep the existing Stage 1 program for this phase.
   Save the Release host and its runtime under `.bootstrap/`, separate from `bin/`.
2. Keep the platform scripts small. Use the Release host to compile a shared FPAS driver in `tools/build/`.
   Reuse the driver until its inputs change.
   If the host is missing or incompatible, report the platform's bootstrap command. Never start a bootstrap implicitly.
3. Use the host's `build` command on [fpas.fpasproj](../../src/fpas/compiler/fpas.fpasproj) with `--std-root src/fpas/std` and a persistent `--cache-dir`.
   Let the CLI resolve imports and reuse unit packages. Remove duplicate import scans from the development path.
4. Build into a separate directory. Validate the executable and its runtime before updating `bin/`.
   For a private CLI edit, reuse the runtime, standard library archive, CUI and guides.
   Preserve [unit cache compatibility](../pascal/program-structure/build/unit-objects.md#prebuilt-standard-library-archive) and invalidate affected outputs when their inputs change.
5. Keep the locks, recovery after interrupted publication and test selection from the [build driver](../pascal/program-structure/build/build-source.md#build-driver).
   Run the full suite when the affected tests are unknown. Keep release verification independent of development caches.

### Verify the split

- On Windows and Linux, bootstrap from empty outputs. Then remove CMake and the C toolchain from the test process's search path.
- Run an unchanged build, a private CLI edit and its focused tests. Check the edited help text and verify that the host stays byte-identical.
- Test a missing host, a failed compilation and an interrupted update. Verify that the last working SDK remains usable.
- Compare the first edit and a warm edit with the baseline. Restore the native tools for the full suite and distribution checks.

## Build sequence

The following changes apply only to the dedicated bootstrap scripts. Both compiler stages remain.

| Step | Current build | Proposed build |
| --- | --- | --- |
| Generate Stage 1 | The C compiler builds [bootstrap.fpas](../../src/fpas/compiler/bootstrap.fpas). | The C compiler builds the full CLI from `fpas.fpas`. |
| Build the target runtime archive | Stage 1 accepts a private `--runtime` argument. | Stage 1 runs `runtime build --force`. |
| Build Stage 2 | Stage 1 accepts positional paths for the project, output, standard library and archive. | Stage 1 runs `build --release` on [fpas.fpasproj](../../src/fpas/compiler/fpas.fpasproj). |
| Publish the SDK | The optimized compiler builds the [standard library archive](../pascal/program-structure/build/unit-format.md#standard-library-build). | Keep this step and publish only Stage 2. |

## Performance priorities

The [earlier clean builds](../pascal/program-structure/build/bootstrap-arrays.md#full-bootstrap-times) give these median times in seconds across three runs per platform.
Machine load varied. Use these results to select experiments and repeat the measurements on the current sources.

| Work | Windows | Linux in WSL |
| --- | ---: | ---: |
| C compilation, linking and packaging | 13.5 | 10.8 |
| C compiler generates Stage 1 | 0.43 | 0.25 |
| Stage 1 builds the runtime archive | 6.85 | 6.08 |
| Stage 1 builds the Release compiler | 44.69 | 43.39 |
| Release compiler builds the standard library | 96.7 | 54.0 |
| Complete bootstrap, including configuration and publication | 197.7 | 200.3 |

### Improve the machine code that Stage 1 runs

The median time to generate Stage 1 was below half a second on both platforms.
Stage 1 spent most of its time building Stage 2. One Windows run copied 9.26 GB during array replacements in that step.
Keep the entry point and runtime exporter fixed when comparing changes to the C backend.

1. Profile the runtime archive and Stage 2 builds separately. Rank array and record copies by caller and bytes copied.
2. Extend [private array updates](../pascal/program-structure/build/bootstrap-arrays.md#buffer-ownership) only where the compiler can prove that writes preserve snapshots and borrows.
3. Check repeated stack loads and stores in the [x86-64 emitter](../../src/bootstrap/codegen/x64/generate.c).
   Test keeping scalar values in registers between adjacent instructions. Preserve live roots, calling conventions and debug behavior.
4. Measure each change with the phase 6 procedure. Check that the runtime archive and Stage 2 executable remain byte-identical.

Keep whole-program optimization in the FPAS compiler. A second optimizer in C would duplicate that work.
Track [standard library costs](build-performance.md#remaining-sdk-and-test-work) separately because Stage 2 builds the library.

## 2. Share native standard library bindings

Trace the imports of the full CLI on Windows and Linux.
Compare the [C prelude](../../src/bootstrap/prelude.c) and [name resolution](../../src/bootstrap/lowering/reference.c) with the [FPAS built-in units](../../src/fpas/compiler/compiler/source/units/builtins.fpas).
The C prelude registers four file operations. The full CLI also uses console, process and pipe operations.

1. Map each required FPAS member to its host operation or existing compiler instruction.
2. Share operation names, parameter modes, result types and release operations wherever both compilers need the same data.
3. Check each mapping against the [host catalog](../../src/bootstrap/support/host/catalog_shapes.h) and the [runtime dispatcher](../../src/fpas/runtime/native/runtime/host.fpas).
4. Keep these definitions available to the first C build without an installed FPAS SDK.

## 3. Complete C support for the CLI

Source inspection identified these gaps. Confirm them with small programs and record any additional failures during phase 4.
Check parser coverage against the [bootstrap tests](../pascal/program-structure/build/bootstrap-source.md#tests).
Track syntax gaps, missing host imports and missing code generation separately.

| Dependency | Required work |
| --- | --- |
| `Std.Console.Native` | Resolve console output, error output, terminal input and terminal handles. |
| `Std.Process` and `Std.Process.Native` | Bind `ExecutablePath`, `Environment`, `SetExitCode`, clocks, child processes, events and signals. |
| `Std.Io.Fs` and `Std.Io.Fs.Native` | Load the [FPAS file system unit](../../src/fpas/std/io/fs.fpas). Bind native metadata, directory, file, lock, stream and digest operations. |
| `Std.Io.Pipes.Native` | Bind pipe creation, connection, sharing, I/O and cleanup. |
| Host resources | Match [FPAS type mappings](../../src/fpas/compiler/compiler/lowering/types.fpas). Check borrowed handles and release owned handles once on success and failure. |
| `Std.Bytes.Scan` | Use the [portable implementation](../../src/fpas/std/bytes/scan/portable.fpas) for Stage 1. Keep the [FPASM kernel](../../src/fpas/std/bytes/scan.fpasm) for the optimized compiler. |

### FPASM dependencies

At `a8ea47c69`, the [full CLI build](build-performance.md#units-checked-and-reused) checked 606 files on each platform with an empty development cache.
Both traces contained one `.fpasm` file. `Std.Bytes.Scan` exports `UntilEither` with baseline and AVX2 implementations.
Stage 1 already compiles FPASM when it builds Stage 2.

At `c9779bf7a`, the FPASM parser, semantic checks and lowering alone covered 2,624 lines across 15 FPAS files.
Recheck the dependency list on both platforms.
Reconsider FPASM support in C only if a required kernel lacks a suitable portable equivalent and measurements justify the maintenance cost.

Check the scan calls in [streams](../../src/fpas/std/io/streams.fpas), [browse](../../src/fpas/compiler/compiler/cli/commands/browse/command.fpas) and [search](../../src/fpas/compiler/compiler/cli/commands/browse/search.fpas).
Both stages target x86-64, so an architecture check alone cannot select the portable unit.
Keep the [C unit resolver](../../src/bootstrap/frontend/unit.c) diagnostic for other unsupported FPASM imports.
Verify that the C build selects the portable unit and that Stage 1 selects the kernel when building Stage 2.
Compare the portable routine with each supported kernel variant.
Cover empty inputs, misses, offsets at or past the end and matches across 16-byte and 32-byte boundaries.

## 4. Build the full CLI with the C compiler

1. Build `fpas-bootstrap` from source in an isolated build tree with no installed SDK or prebuilt archives.
2. Pass `src/fpas/compiler/fpas.fpas` and `--std-root src/fpas/std` to `fpas-bootstrap`. Write Stage 1 to its own directory.
3. Verify `--version`, `--help`, diagnostics and exit codes. Add a regression test for each new compiler failure.
4. Follow the [release verification procedure](../../cmake/build/release.cmake). Copy runtime sources into `runtime/` beside Stage 1.
5. Select the checkout's standard library explicitly. Clear inherited SDK root overrides and isolate all caches.
6. Run `runtime build --force` with Stage 1. Check that the [CLI](../../src/fpas/compiler/compiler/cli/shared/toolchain.fpas) selects the new sibling archive.
7. From the repository root, run Stage 1 with `build --release` and the relative project path `src/fpas/compiler/fpas.fpasproj`.
8. Use Stage 2 to rebuild the archive and compiler. Compare both files byte for byte with the corresponding Stage 1 outputs.

The C compiler only needs to read the program source and its imports. Stage 1 reads the project manifest.
Before removing the existing entry point, complete this sequence on both platforms.
Use the phase 6 procedure to compare both entry points with the same C backend.

## 5. Remove the separate bootstrap program

- Replace the private Stage 1 commands and source exclusions in [CMake](../../CMakeLists.txt) with the verified sequence.
- Track the full CLI dependencies, including the portable scan unit. Preserve the FPASM dependencies of the Release build.
- Remove `bootstrap.fpas` and [bootstrap.fpasproj](../../src/fpas/compiler/bootstrap.fpasproj) from the source tree and [workspace](../../fpas.workspace).
- Update the [build input keys](../../cmake/build/inputs.cmake). Verify that ordinary compiler edits still reuse the stable Release host.
- Update the [C compiler help](../../src/bootstrap/main.c), handbook, source links and this plan. Remove references to the deleted files.
- Verify that a failed build leaves the published SDK intact.

## 6. Compare time, memory and code size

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

## 7. Evaluate direct generation of the Stage 1 runtime

The [native build](../../cmake/native.cmake) uses a [runtime exporter](../../src/bootstrap/output/runtime_driver.c) to translate FPAS runtime routines to C.
The host C compiler optimizes these routines for Stage 1. Stage 1 builds the separate SDK runtime archive from FPAS source.

Keep the exporter through phase 6. Evaluate its removal in a separate experiment.
Start with the [runtime operations that need the bundled image](../../src/bootstrap/codegen/x64/memory.c).
List missing runtime operations, callbacks, imports, startup code and platform support for Windows and Linux.
Compare the exporter and build rules that could disappear with the C code required to replace them.

Proceed only if the change reduces maintenance work and preserves full bootstrap performance.
A slower Stage 1 runtime can outweigh the time saved during C compilation.
Keep the C backend focused on operations that the compiler, runtime and their dependencies need.

## Acceptance checks

- Verify that ordinary compiler edits use the saved FPAS host without invoking CMake or the C compiler on either platform.
- Build from empty outputs with the C11 toolchain on Windows and Linux. Use the same FPAS entry point for both stages.
- Keep whole-program Release optimization. Verify that the published compiler reproduces the runtime archive and compiler byte for byte on each platform.
- Run the [bootstrap tests](../pascal/program-structure/build/bootstrap.md#verification-entry-points), `test --all` and [distribution verification](../pascal/program-structure/build/distribution.md#verification) on both platforms.
- Report the effects of Stage 1 code generation, the CLI switch and runtime export separately.

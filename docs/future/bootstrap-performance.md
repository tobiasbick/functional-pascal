# Bootstrap performance and code size

Separate the full bootstrap from everyday compiler builds first.
Then use [fpas.fpas](../../src/fpas/compiler/fpas.fpas) as the only compiler entry point.
Keep the C11 bootstrap compiler. Its parser must accept the full [FPAS grammar](../specs/grammar.ebnf) for `source_file`.
Extend C code generation only where the compiler, runtime or their dependencies require it.
Keep the separate `kernel_file` grammar, FPASM checks and kernel code generation in the [FPAS compiler](../pascal/program-structure/compiler/fpasm.md#compiler-sources).
Measure the change against the [full bootstrap](../pascal/program-structure/build/bootstrap.md) target of less than 120 s from empty outputs.

## 1. Separate bootstrap and development builds

Use the [SDK commands](../pascal/program-structure/build/sdk-driver.md) for ordinary compiler edits.
Keep the existing Stage 1 program until the direct build in phase 4 passes on both platforms.

| Task | Entry point | Native tools |
| --- | --- | --- |
| Build the complete SDK from source | [`.\bootstrap.ps1`](../../bootstrap.ps1) or [`./bootstrap.sh`](../../bootstrap.sh) | CMake, C11 toolchain |
| Update the working SDK | `fpas sdk build` | None |
| Update and test affected code | `fpas sdk test` | For native checks and tests that call these tools |
| Check all projects and tests | `fpas sdk test --all` | CMake, CTest, C11 toolchain |
| Verify both self-builds and package the Release SDK | `fpas sdk dist` | CMake and native prerequisites |
| Clear the development outputs and caches | `fpas sdk clean` | None |

The [PowerShell](../../build.ps1) and [shell](../../build.sh) wrappers select the saved Release host.
The CLI owns the development build. Keep the host and its runtime separate from `bin/`.
If the host is missing or incompatible, report the platform's bootstrap command.
Never start a bootstrap implicitly.

### Development build

1. Use the host to build [fpas.fpasproj](../../src/fpas/compiler/fpas.fpasproj) with `--std-root src/fpas/std` and a persistent `--cache-dir`.
   Let the compiler resolve imports and reuse unit packages. Use the recorded bootstrap dependencies to identify incompatible inputs.
2. Check the candidate executable and runtime before updating `bin/`.
   For a private CLI edit, reuse the runtime, standard library archive, CUI and guides.
   Preserve [unit cache compatibility](../pascal/program-structure/build/unit-objects.md#prebuilt-standard-library-archive).
3. Keep the locks, recovery after interrupted publication and test selection from the [build driver](../pascal/program-structure/build/build-source.md#build-driver).
   Run the full suite when the affected tests are unknown. Keep release verification independent of development caches.

### Verify the split

- On Windows and Linux, bootstrap from empty outputs. Then remove CMake and the C toolchain from the test process's search path.
- Run an unchanged build, a private CLI edit and its focused tests. Check the edited help text and verify that the host stays byte-identical.
- Test a missing host, a failed compilation and an interrupted update. Verify that the last working SDK remains usable.
- Compare the first edit and a warm edit with the [baseline](build-performance.md#paired-edit-times). Restore the native tools for the full suite and distribution checks.

### Verification results

The full runs used eight FPAS test workers on each host.
The Windows runs used MSVC 19.52 and CMake 4.4.4. The Linux runs used GCC 15.2 and CMake 4.2.3 on the WSL file system.

| Platform | Workspace tests at `385985a7a` | Workspace tests with the SDK commands | CTest checks on each version |
| --- | ---: | ---: | ---: |
| Windows x86-64 | 4,140 | 4,145 | 8 |
| Linux x86-64 in WSL | 4,157 | 4,162 | 8 |

All tests passed on the native hosts. On Windows, 14 tests failed in the restricted environment.
The same tests passed outside that environment, both separately and as part of the full run.

- A missing host stopped the command before configuration. A syntax error left the installed SDK usable.
- The wrappers restored all 1,028 files in a missing `bin/`. Two concurrent repairs preserved local files.
- The installer recovered the previous SDK after an interruption, including the executable that ran the command.
- Both release builds reproduced the compiler and runtime byte for byte. A second invocation reused the verified package.
  Each extracted SDK created, checked, built and ran a console project without access to the native build tools.

After a private change to the `init` help text, `fpas sdk dist` took 125.2 s on Windows and 123.3 s in WSL when each ran alone.
Both times include a new Release compiler, the two self-build comparisons, packaging and publication.
A separate WSL run took 194.2 s while the Windows tests ran.
The [180 s budget](build-performance.md#command-budgets) needs more samples before these single runs can establish a stable result.

### Edit times with the SDK commands

The comparison uses the [CLI and library edits](build-performance.md#workloads) at `385985a7a` and with the SDK commands.
The baseline includes the startup of PowerShell 7.7 with `-NoProfile -NonInteractive` or the Linux shell script.
The new commands ran directly from `bin/` with CMake and the C toolchain outside the search path.
Each platform ran separately. Each row gives the median and range in seconds for three pairs with alternating order.
The last column counts pairs in which the new command took less time.

The first edit starts without a development compiler or development cache.
Each warm edit starts with a copy of the cache from a different edit to the `init` help text.
The test caches and operating system file caches stay in place.
Timing includes publication and the selected checks. It excludes the help and file comparisons and the restoration of the original sources.
Every compiler edit changed the installed help text. The saved host, runtime, standard library archive, CUI and language guide stayed byte-identical.

| Platform | Workload | Previous command | SDK command | Median change | Faster pairs |
| --- | --- | ---: | ---: | ---: | ---: |
| Windows | Unchanged SDK | 1.073 (1.019–1.091) | 0.327 (0.322–0.418) | −69.5% | 3/3 |
| Windows | Unchanged test inputs | 1.712 (1.660–1.902) | 0.555 (0.488–0.561) | −67.6% | 3/3 |
| Windows | First CLI edit and 8 tests | 63.114 (42.665–64.571) | 64.982 (36.696–65.593) | +3.0% | 1/3 |
| Windows | Warm CLI edit and SDK publication | 9.688 (9.625–9.762) | 6.801 (6.754–6.802) | −29.8% | 3/3 |
| Windows | Warm CLI edit and 8 tests | 13.130 (12.603–13.426) | 9.749 (9.361–9.990) | −25.8% | 3/3 |
| Windows | Library edit, 1 example and 6 tests | 6.962 (6.732–9.206) | 4.374 (3.756–5.676) | −37.2% | 3/3 |
| WSL | Unchanged SDK | 0.222 (0.219–0.267) | 0.205 (0.192–0.234) | −7.7% | 2/3 |
| WSL | Unchanged test inputs | 0.770 (0.769–0.784) | 0.402 (0.388–0.410) | −47.8% | 3/3 |
| WSL | First CLI edit and 8 tests | 72.515 (70.590–75.519) | 72.273 (68.645–73.599) | −0.3% | 1/3 |
| WSL | Warm CLI edit and SDK publication | 8.321 (7.971–8.392) | 6.665 (6.585–6.866) | −19.9% | 3/3 |
| WSL | Warm CLI edit and 8 tests | 13.764 (9.252–13.843) | 8.763 (8.333–12.256) | −36.3% | 3/3 |
| WSL | Library edit, 1 example and 6 tests | 3.855 (3.792–3.929) | 3.190 (3.163–3.969) | −17.3% | 2/3 |

Both platforms took less time in every pair with a warm compiler edit.
The first edit showed no consistent improvement. The Windows times varied from 36.7 to 65.6 s across both versions.
Keep the [first development build](build-performance.md#21-first-development-build-after-bootstrap) as a separate performance task.

### Source size of the split

The comparison with `385985a7a` counts physical source lines, including comments and blank lines.
It excludes generated files and documentation.

| Source | Added | Removed | Net change |
| --- | ---: | ---: | ---: |
| FPAS compiler, including the SDK commands | 1,880 | 25 | +1,855 |
| CMake | 118 | 428 | −310 |
| PowerShell and shell scripts | 40 | 4 | +36 |
| FPAS tests | 246 | 29 | +217 |
| C bootstrap | 0 | 0 | 0 |

The SDK commands account for 1,818 lines in 15 units.
The [FPAS driver](../pascal/program-structure/build/sdk-driver.md) and the [native installer](../../cmake/build/install.cmake) both need to recover an interrupted update.
The first bootstrap must work without an installed CLI.

| Release executable | `385985a7a` | With SDK commands | Change |
| --- | ---: | ---: | ---: |
| Windows x86-64 | 21,558,804 bytes | 22,037,012 bytes | +2.2% |
| Linux x86-64 | 21,471,476 bytes | 21,947,068 bytes | +2.2% |

### Clean bootstrap checks

Each build started with empty outputs. These are single runs. Other builds and tests ran at the same time.
Use these times to check the scale of the work. Use the [phase 6 procedure](#6-compare-time-memory-and-code-size) to measure a speed change.

| Platform | `385985a7a` | With SDK commands |
| --- | ---: | ---: |
| Windows x86-64 | 264.6 s | 309.1 s |
| Linux x86-64 in WSL | 253.7 s | 274.1 s |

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

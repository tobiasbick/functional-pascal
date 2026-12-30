# Build performance

Reduce the time from an edit to a passing regression test to one tenth of the baseline.
Optimize the first compiler edit after [bootstrap](../pascal/program-structure/build/bootstrap.md#verify-a-change).
The [first compiler edit and eight CLI tests](#paired-edit-times) took 39.062 s on Windows and 34.901 s in WSL.
The 10× target requires 3.903 s on Windows and 3.833 s in WSL with the same fresh development cache.
Neither platform met this target.

## Status

| Work | Status | Result or next step |
| --- | --- | --- |
| [1. Edit and test cycle](#1-measure-the-edit-and-test-cycle) | Complete | Both revisions passed the help check and full test suite on both platforms. [42 pairs](#paired-edit-times) establish the baseline. |
| [2. SDK and test costs](#2-reduce-sdk-and-test-costs) | Partial | See the [first development build](#21-first-development-build-after-bootstrap). Measure source discovery, hashing, compiler startup, unit reads and SDK publication separately. |
| [SDK archive checks](#paired-builds) | Complete | All seven checks passed. Project builds took less time in all 144 pairs. |
| [3. Compiler builds](#3-measure-compiler-builds) | Open | Record C0 and W0–W3 for `fpas` and `gui-gallery` on both platforms. |
| [4. Compiler memory use](#4-reduce-compiler-memory-use) | Open | Measure C0 peak memory and verify the 30% reduction target for both managed allocations and ARC time. |

## Command budgets

Time the complete [build command](../pascal/program-structure/build/bootstrap.md#verify-a-change), including startup and SDK publication.
Use a compatible host unless the scenario calls for empty build outputs.
Only the repeat `dist` measurement meets its target on both platforms.

| Scenario | Target | Windows x86-64 | Linux x86-64 in WSL | Result |
| --- | ---: | ---: | ---: | --- |
| Unchanged local SDK | < 0.5 s | 0.934 s | 0.178 s | Only WSL meets the target. |
| Private compiler edit and SDK update, warm cache | < 3 s | 8.594 s | 6.281 s | Both platforms exceed the target. |
| Same edit and `test`, warm cache | < 10 s | 11.743 s | 7.481 s | Only WSL meets the target. |
| Library leaf edit and `test` | < 5 s | 6.279 s | 3.620 s | Only WSL meets the target. |
| Repeat verified `dist` | < 5 s | 1.89 s | 0.50 s | Both platforms meet the target. |
| `dist` after a private compiler edit | ≤ 180 s | 64.07–64.36 s | — | Windows meets the target. Measure WSL. |
| `bootstrap` from empty outputs | < 120 s | — | — | Measure the current sources on both platforms. |

The first four rows use [candidate medians](#paired-edit-times) from three runs per platform.
The two `dist` rows use earlier measurements. Single values are medians of three warm runs. Ranges cover two runs.
A dash means no comparable measurement is available.
A forced bootstrap in a configured tree took 499 s on Windows and 353 s on Linux under load.
The [clean bootstrap measurements](../pascal/program-structure/build/bootstrap-arrays.md#full-bootstrap-times) used a different source revision.
Even the fastest runs exceeded 120 s on both platforms.

## 1. Measure the edit and test cycle

### Comparison

Compare `a8ea47c69` with its first parent `f1f06ea2d` to check the edit cycle after SDK archive reuse.
Both copies use the same [corrected import tracking](../../cmake/build/imports.cmake) and [driver test](../../tests/native/toolchain/builddriver.fpas).
This comparison cannot measure the effect of the import correction itself.
Both copies also use the [sampler test](../../tests/native/graphics/samplers.fpas) from `a8ea47c69`.
The older test expected the same mipmap settings for nearest and linear sampling.
Each compiler, runtime and standard library comes from its own revision.
The edited compiler at `f940e0d09` failed the Windows help check. It supplies no baseline time.

Use separate copies under `.temp-data/` on native Windows and on the Linux file system in WSL.
Both systems use an AMD Ryzen AI 9 HX PRO 370 with 24 logical processors.
The timed tests use eight FPAS workers.

| Platform | Build tools | Timed command |
| --- | --- | --- |
| Windows 11 Pro | CMake 4.4.4, Visual Studio 2026, MSVC 19.52.37032.0 | PowerShell 7.6.11 with `-NoProfile -NonInteractive -WorkingDirectory DIR -File DIR\build.ps1 test` |
| Ubuntu 26.04.1 LTS in WSL 2 | CMake 4.2.3, Unix Makefiles, GCC 15.2.0 | `./build.sh test` |

### Compiler inputs

The [compiler](../../src/fpas/compiler/compiler/source/units/builtins.fpas) lists built-in units in `PublicUnits` and `IsIntrinsic`.
The public list refers to the [atomics unit](../../src/fpas/compiler/compiler/source/units/atomics.fpas) by name.
The previous import scan missed these declarations and selected all 708 standard library files.
An edit to `MagnitudeSquared` then rebuilt the compiler, the runtime and the SDK archive.
With the correction, CMake tracks 62 standard library files across the bootstrap, runtime and compiler builds.
An unknown import still selects the entire library.

### Full tests before timing

Each copy passed `test --all`, including the import regression test and eight CTest checks.
The full suites differ by seven cases. Compare only the matching workloads below.

| Platform | Workspace tests at `f1f06ea2d` | Workspace tests at `a8ea47c69` | FPAS workers | CTest jobs |
| --- | ---: | ---: | ---: | ---: |
| Windows | 4,114 | 4,121 | 8 | 24 |
| WSL | 4,131 | 4,138 | 4 | 6 |

Concurrent Linux test runs exceeded individual test time limits.
The successful WSL runs used `OMP_NUM_THREADS=6` for `test --all` and kept all time limits.
An earlier probe with the original import scan confirmed that the shared unit edit selected the full suite.
We stopped that probe after test timeouts and excluded it from the comparison.
The full runs, cache preparation and help checks after each build contribute no time to the measurements.

### Cache preparation

1. Run `bootstrap` and `test --all` in each copy to establish a successful test baseline.
2. Save the build receipts and the `.build` test cache. The first compiler edit starts without `dev-cache` or `dev-compiler`.
3. For the warm cache, change the [description of `init`](../../src/fpas/compiler/compiler/cli/commands/initproject.fpas) to `Create a local FPAS starter project.`.
4. Run `test`, restore the original description and run `test` again. Save the resulting state, including both development directories.
5. Before each trial, restore the original sources, SDK, receipts and selected caches at the same paths.
   Use the warm state for the warm compiler edit and the edit through SDK publication. Use the fresh state for all other workloads.
6. Confirm that `test` finds no changed inputs. Keep the operating system file cache.
7. Apply the edit and time the command from process start to exit. Include SDK publication and all selected checks.
8. Run three pairs per workload on an idle host. Reverse the order of the revisions after each pair.
   Start with the baseline on Windows and the candidate in WSL.

### Workloads

- **Compiler.** Set the description to `Create a fresh FPAS starter project.` and run `test` directly.
  Require a new development compiler and all eight [CLI help tests](../../tests/fpas/compiler/conformance/cli/help.fpas).
  After timing, check the exact description with `bin/fpas init --help`. On Windows, use `bin\fpas.exe`.
- **SDK only.** Omit `test` to measure an unchanged SDK or a warm compiler edit through publication.
  Check the description again after timing.
- **Unchanged tests.** Run `test` without an edit. Require the current SDK and no selected tests.
- **Library leaf.** In [`BiasPrecession`](../../src/fpas/std/astronomy/orientation.fpas), bind the matrix to a local constant before returning it.
  Check [the data example](../../examples/std/astronomy/check_data.fpas) and all six [astronomy data tests](../../tests/fpas/std/astronomy/data.fpas) together.
- **Shared library unit.** In [`MagnitudeSquared`](../../src/fpas/std/math/complex.fpas), bind `Z.Real * Z.Real` to a local constant before the addition.
  [`Std.Math.Transforms`](../../src/fpas/std/math/transforms.fpas) also imports this unit.
  The [selection rules for library units](../../src/fpas/compiler/compiler/cli/commands/sdk/leaf.fpas) require a full test run for this edit.
- **Fixed subset.** Make the same `MagnitudeSquared` edit and run the SDK update without arguments.
  Check [coordinates](../../examples/std/math/complex/coordinates.fpas) and [Mandelbrot](../../examples/std/math/complex/mandelbrot.fpas).
  Run the five [bootstrap tests](../../tests/bootstrap/complex.fpas) and seven [standard library tests](../../tests/fpas/std/math/complex.fpas).
  Use the host compiler with the published standard library and runtime, eight workers, a 60 s timeout per test and the `.build` cache.
  Filter `tests/native/native-tests.fpasproj` by `Tests.Bootstrap.Complex.` and `tests/fpas/std/math-tests.fpasproj` by `Tests.Fpas.Std.Math.Complex.`.
  Time these five commands together. This subset omits dependent units and cannot replace the full run.

### Paired edit times

Each time column gives the median in seconds and the minimum and maximum in parentheses.
Each workload uses three pairs per platform with matching cache states and checks.
The 84 timed runs passed 408 tests and 36 example checks in total.
Divide the baseline median by the candidate median to get the ratio. A ratio above 1 means that the candidate took less time.
We repeated the entire Windows series for the first compiler edit because other tests ran during the initial series.
The table includes only the repeat for that workload.

| Platform | Workload | `f1f06ea2d` (s) | `a8ea47c69` (s) | Ratio |
| --- | --- | ---: | ---: | ---: |
| Windows | First compiler edit and eight tests | 39.031 (38.667–39.425) | 39.062 (38.823–39.231) | 0.999× |
| Windows | Warm compiler edit and eight tests | 11.613 (11.555–11.860) | 11.743 (11.651–11.925) | 0.989× |
| Windows | Unchanged `test` | 1.507 (1.462–1.580) | 1.492 (1.471–1.534) | 1.010× |
| Windows | Library leaf, one example and six tests | 6.405 (6.261–6.411) | 6.279 (6.211–6.302) | 1.020× |
| Windows | Fixed subset, two examples and 12 tests | 7.464 (7.373–7.507) | 7.280 (7.238–7.375) | 1.025× |
| Windows | Unchanged SDK | 0.925 (0.921–0.929) | 0.934 (0.928–0.944) | 0.991× |
| Windows | Warm compiler edit through SDK publication | 8.599 (8.495–8.763) | 8.594 (8.520–8.751) | 1.001× |
| WSL | First compiler edit and eight tests | 38.325 (34.790–39.538) | 34.901 (34.640–39.197) | 1.098× |
| WSL | Warm compiler edit and eight tests | 7.519 (7.381–7.788) | 7.481 (7.437–7.634) | 1.005× |
| WSL | Unchanged `test` | 0.531 (0.529–0.532) | 0.528 (0.522–0.536) | 1.006× |
| WSL | Library leaf, one example and six tests | 3.791 (3.763–3.933) | 3.620 (3.592–3.639) | 1.047× |
| WSL | Fixed subset, two examples and 12 tests | 4.486 (4.391–4.732) | 4.264 (4.259–4.360) | 1.052× |
| WSL | Unchanged SDK | 0.178 (0.176–0.178) | 0.178 (0.177–0.179) | 0.998× |
| WSL | Warm compiler edit through SDK publication | 6.442 (6.341–6.892) | 6.281 (6.247–6.348) | 1.026× |

The ranges for the first compiler edit overlap on both platforms.
The candidate took less time in two of the three WSL pairs. Three pairs cannot establish a consistent improvement.
The build driver reports phase times in whole seconds.
For the first edit at `a8ea47c69`, the development compiler build took 32–33 s on Windows and 33–37 s in WSL.
With a warm cache, that step took 6 s on Windows and 5–6 s in WSL.
Both revisions reused the standard library index for every library edit in the table.

## 2. Reduce SDK and test costs

### Remaining SDK and test work

- Separate source discovery, hashing, compiler startup, unit reads and SDK publication. Keep the executable identity exact for build receipts.
- Measure library checking, native code generation and archive assembly separately. Compare the total cost with compiling changed units on demand.
- Compare cached and clean diagnostics after an exported signature change, a deleted unit or an incompatible archive format.
- Extend [test selection](../../src/fpas/compiler/compiler/cli/commands/sdk/selection.fpas) only when the dependency data identifies all affected suites.
  Compare each selection with `test --all` after introducing a known failure. Use the full suite for unknown changes.
- The [build configuration](../../CMakeLists.txt) still uses [bootstrap.fpas](../../src/fpas/compiler/bootstrap.fpas) for Stage 1.
  Follow the [bootstrap performance plan](bootstrap-performance.md) to compare this program with a direct build of the full CLI.

### 2.1. First development build after bootstrap

**Complete.** With an empty development cache, a private CLI edit triggered checks for 606 files.
The next edit to the same file triggered one check.
The [build driver](../../cmake/build/host.cmake) reused the Release host and its runtime for both edits.
[Stage 1](../../src/fpas/compiler/bootstrap.fpas) builds an optimized compiler from the [compiler project](../../src/fpas/compiler/fpas.fpasproj).
This step creates no development [unit packages](../pascal/program-structure/build/unit-objects.md) in `dev-cache`.

The [SDK step](../../cmake/build/standard.cmake) keeps the existing `sdk/std/std.fplib` when the library and unit producer match.
The host builds the development compiler with `--std-root src/fpas/std`. This directory contains no archive.
The SDK can publish the same archive even when the development compiler build reads the library sources.

#### Units checked and reused

Use the [candidate and toolchains from the edit measurements](#comparison) on both platforms.
Start with an empty build directory and run `bootstrap`.
Apply the [first CLI edit](#workloads) and run the SDK update without arguments.
Then change the description to `Create a second FPAS starter project.` and repeat the update.
Compare SHA-256 digests before and after each update.
The host executable and identity, runtime and SDK archives, and both build receipts stayed unchanged.
Both updates published a development compiler that displayed the edited description.

Repeat the host compiler command with [JSON Lines progress](../pascal/program-structure/cli/cli-progress.md) and a separate empty cache.
Keep that cache for the second edit. Count one `phase.started` event with `check` or `reuse` per file.
On each platform, both trace runs reproduced the corresponding driver executable and all 606 local packages byte for byte.
Repeat the two edits with `--std-root` set to the staged `sdk/std` to test archive reuse.

| Inputs on each platform | Files | First edit, source root | First edit, SDK root | Second edit, either root |
| --- | ---: | --- | --- | --- |
| `Compiler.*` | 546 | Check 546 | Check 546 | Check 1, reuse 545 |
| `fpas.fpas` | 1 | Check 1 | Check 1 | Reuse 1 |
| `Std.*` | 59 | Check 59 | Reuse 59 | Reuse 59 |
| Total | 606 | Check 606 | Check 547, reuse 59 | Check 1, reuse 605 |

Both platforms checked 543 common compiler units.
Windows also checked `Compiler.Backend.Formats.Pe` units `Headers`, `Imports` and `Writer`.
Linux also checked `Compiler.Backend.Formats.Elf` units `Glibc`, `Headers` and `Writer`.
Both platforms used the same standard library units.
The largest groups were `Std.Text` (26), `Std.Collections` (10), `Std.Io` (9) and `Std.Process` (5).
The other groups were `Std.Bytes` (3), `Std.Math` (3), `Std.Time` (2) and `Std.Console` (1).

Only [`Compiler.Cli.Commands.InitProject`](../../src/fpas/compiler/compiler/cli/commands/initproject.fpas) needed another signature and body check on the second edit.
The [checker](../../src/fpas/compiler/compiler/analysis/checkcache.fpas) can still update flow information after it restores an interface.
With the SDK root, it wrote five local `Std.Text.Regex` packages and three `Std.Text.Unicode` packages after reusing all 59 interfaces.
This accounts for 555 local packages on the first edit.

#### Native code and package changes

Decode the [code and specialization sections](../pascal/program-structure/build/unit-format.md) separately from the semantic checks.
With the source root, 545 compiler units and the program stored concrete routines on the first edit.
[`Compiler.Output.BuildEvents`](../../src/fpas/compiler/compiler/output/buildevents.fpas) declares types only.
None of the 59 local standard library packages contained native code.

On the second edit, 603 of 606 packages remained byte-identical.
The code section changed in `Compiler.Cli.Commands.InitProject` and [`Compiler.Ssa.Scratch`](../../src/fpas/compiler/compiler/ssa/scratch.fpas).
The `Scratch` package retained only `Region.Drop` in its code section, down from 24 concrete routines.
The specialization section changed in [the program](../../src/fpas/compiler/fpas.fpas).

Count `native.routine` events with names that start with `Std.` and subtract the matching `native.routine.reused` events.
This counts routines that the native emitter generated directly.
On both edits and platforms, the source root required 363 such routines and the SDK root required 22.
The [object cache](../../src/fpas/compiler/compiler/output/cache/objects.fpas) can supply an object that the same build just created.
The event counts alone cannot identify objects from a previous build.

#### Repeat bootstrap with a populated cache

Restore the original CLI description after the second edit. Keep the build directory and run `bootstrap` again.
Both platforms rebuilt the Release host with the same executable and unit producer digests.
The driver kept the SDK archive and all 606 development packages byte for byte.
Apply the first edit again. The host checked only `Compiler.Cli.Commands.InitProject` and reused 605 interfaces.
The `Scratch` package again contained 24 concrete routines. Its code section matched the first build byte for byte.
A repeat bootstrap with a compatible producer therefore retained the benefit of the populated cache.
This result does not cover changes to the runtime or the unit producer.

#### Effect of the SDK archive on the first edit

The archive increased the first compiler build time in all six pairs.
Keep the source root for this command. Reusing the 59 standard library interfaces still leaves 547 local inputs to check.

Time the Release host from process start to exit with the first CLI edit and `--progress off`.
Use an empty cache and a new output file for every run. Use the same paths in each pair.
Copy the standard library sources to one directory. Change only the presence of the matching `std.fplib` in that directory.
Alternate the order across three pairs per platform. Start with sources alone on Windows and with the archive in WSL.
Exclude the build wrapper, SDK publication and all checks after the compiler exits.

| Platform | Sources only (s) | Same sources with archive (s) | Increase in median |
| --- | ---: | ---: | ---: |
| Windows | 32.155 (31.159–32.957) | 33.858 (33.847–34.017) | 5.3% |
| WSL | 33.049 (32.591–33.196) | 35.883 (35.398–36.734) | 8.6% |

Each time column gives the median and the minimum and maximum in parentheses.
All 12 compilers displayed the edited `init --help` description.
On each platform, the three builds of each variant reproduced its traced executable byte for byte.
The two variants produced different executables.
Both variants passed all eight [CLI help tests](../../tests/fpas/compiler/conformance/cli/help.fpas) on both platforms.

### Avoid repeated reads and hashing of `std.fplib`

**Complete.** When the archive is stable, a project build reads it once and computes its SHA-256 digest at most once.
Across the three cache settings, [median project build times](#paired-builds) fell by 19.5–32.7% on Windows and 25.9–45.8% in WSL.

A reported Fibonacci build took about 10.5 s through the project and 4.0 s through the source file with `--cache-max-mb 0`.
Reported warm cache hits took 0.84 s and 0.12 s respectively.
The [local measurements](#fibonacci-build-times) confirm the difference between the two paths on a different host.
These observations are outside the command budgets.

Both build paths can [open and validate the SDK archive](../../src/fpas/compiler/compiler/workspace/fplib.fpas).
The [project loader](../../src/fpas/compiler/compiler/workspace/store.fpas) keeps the archive that supplied the embedded SDK index.
The [standalone build](../../src/fpas/compiler/compiler/cli/commands/build.fpas) starts with an empty input snapshot.

1. The [Fibonacci build test](../pascal/program-structure/cli/benchmarks.md#project-and-source-builds) passes on Windows and Linux in WSL.
   It builds the same source through `fib.fpasproj` and directly through `fib.fpas` with identical imports, SDK and release options on each platform.
   Each build has its own output path and cache directory. Both programs print `checksum=832040` with `--quick`.
2. The [build times](#fibonacci-build-times) cover disabled caching, an empty cache and a warm hit on both platforms.
3. Separate [archive measurements](#archive-accesses) count complete reads, byte comparisons and SHA-256 calls at each build step.
4. [Project capture](../../src/fpas/compiler/compiler/workspace/capture.fpas) records the archive fingerprint separately from the manifest bytes.
   The [SDK digest](../../src/fpas/compiler/compiler/workspace/sdkindex.fpas) covers source files and manifests. Different archive payloads can share that digest.
5. [Each target](../../src/fpas/compiler/compiler/source/files/inputs.fpas) receives the same fingerprint.
   [File checks](../../src/fpas/compiler/compiler/source/files/fingerprints.fpas) permit reuse only for stable files with matching identity, size, modification time and change time.
   [Publication](../../src/fpas/compiler/compiler/output/incremental.fpas) verifies the inputs again. When metadata is insufficient, the compiler hashes the file again.
6. The [SDK cache tests](../../tests/fpas/compiler/conformance/build/sdkcache.fpas) replace an archive with a different one of the same size, corrupt it, remove it and restore it.
   They also replace it between capture and publication. The build rejects the change and leaves no new executable or build record.
7. The [paired builds](#paired-builds) compare both paths with the same compiler options. The archive counts check the warm project hit separately.

#### Fibonacci build times

The [benchmark runner](../pascal/program-structure/cli/benchmarks.md#project-and-source-builds) used SDKs built from `b3de105f1` on one AMD Ryzen AI 9 HX PRO 370 host.
Native Windows and Linux in WSL ran separately on their own filesystems.
The runner used the installed runtime archive and cleared both SDK root overrides.
Specifying `--runtime-root` for the installed directory prepares a [custom runtime](../pascal/program-structure/build/runtime-archive.md) on first use.
That work would affect the first sample in a run without a warmup.
After one warmup round, each platform ran six unprofiled rounds with `--release`.
Each input ran first in three rounds. The operating system retained its file cache.

Each cell gives the median elapsed time in milliseconds and the minimum–maximum range in parentheses.

| Compiler cache | Windows project | Windows source | WSL project | WSL source |
| --- | ---: | ---: | ---: | ---: |
| Disabled (`--cache-max-mb 0`) | 640.8 (639.0–651.2) | 496.4 (486.8–513.2) | 772.0 (703.1–801.8) | 524.3 (502.4–529.6) |
| Empty (512 MB limit) | 565.9 (559.0–593.0) | 417.5 (410.2–450.2) | 636.5 (615.6–679.0) | 428.1 (415.9–446.7) |
| Warm hit (512 MB limit) | 156.7 (152.8–157.6) | 23.8 (20.9–25.5) | 219.7 (207.2–245.9) | 5.9 (5.5–6.4) |

The project took longer in all 36 measured pairs. The compiler confirmed all 24 warm hits.
These timings include compiler startup and shutdown.

#### Archive accesses

Separate Release builds used temporary counters for the path that ends in `std.fplib`.
These runs specified the runtime root and prepared its archive before counting.
The counters recorded each complete read, comparison of two buffers and SHA-256 calculation.
They counted bytes requested from the file system, including reads served by the operating system cache.
One archive contained 53,228,704 bytes on Windows and 57,287,636 bytes in WSL.
Each index load also checked the archive checksum over all bytes except the four-byte trailer.
The SHA-256 counts exclude this checksum.

On the baseline, a project build read the file once for the index, once for the manifest snapshot and once to compare that snapshot with the live file.
On a miss, the compiler hashed the snapshot and read the file a fourth time to hash it before publication.
This processed 212,914,816 bytes of file input on Windows and 229,150,544 bytes in WSL.
The two SHA-256 calculations covered 106,457,408 and 114,575,272 bytes, respectively.
The warm project build still read 159,686,112 and 171,862,908 bytes and compared one pair of complete buffers.

With the change, each project build read the archive once for the index.
On a miss, capture hashed the loaded bytes once. Publication verified the same file identity, size and timestamps.
On a warm hit, capture and both target checks reused the stored fingerprint.
Both platforms produced the following counts for a stable archive. Each cell gives the baseline count followed by the candidate count.

| Input | Cache | Full reads | Full comparisons | SHA-256 calls |
| --- | --- | ---: | ---: | ---: |
| Project | Disabled or empty | 4 → 1 | 1 → 0 | 2 → 1 |
| Project | Warm | 3 → 1 | 1 → 0 | 0 → 0 |
| Source | Disabled or empty | 1 → 1 | 0 → 0 | 0 → 0 |
| Source | Warm | 0 → 0 | 0 → 0 | 0 → 0 |

With the persistent cache disabled, a workspace with two programs used one archive read and one SHA-256 calculation across both targets.
The same test with a future modification time computed the fingerprint from the loaded bytes for each project.
It read and hashed the file again before each publication.

On both platforms, a separate check populated the persistent cache and then overwrote the archive in place.
The replacement had the same file identity, size, modification time and embedded SDK index. Its change time differed.
The next build recorded the new archive fingerprint. The build after that reused the executable.
Both programs printed `checksum=832040`.

The table below gives the elapsed milliseconds outside the [compiler phase timers](../pascal/program-structure/cli/profiling.md#profile-the-compiler).
Each value comes from one run with the installed runtime after a warmup. These runs used the phase timers without the archive counters.
Subtract the times for parsing, semantics, SSA lowering, optimization, code generation and linking from the time of the compiler process.
The remainder includes startup, input checks, other file operations and shutdown. On a hit all six phase timers were zero.
Use the [paired builds](#paired-builds) to compare speed across multiple samples.

| Input | Cache | Windows baseline | Windows candidate | WSL baseline | WSL candidate |
| --- | --- | ---: | ---: | ---: | ---: |
| Project | Disabled | 281.2 | 158.3 | 330.4 | 169.5 |
| Project | Empty | 276.7 | 159.1 | 323.2 | 173.6 |
| Project | Warm | 155.7 | 102.5 | 212.5 | 114.1 |
| Source | Disabled | 57.9 | 59.8 | 36.2 | 37.4 |
| Source | Empty | 54.0 | 58.8 | 37.3 | 37.1 |
| Source | Warm | 22.3 | 20.8 | 5.8 | 6.1 |

#### Paired builds

The same host ran two sets of 12 rounds per platform with one warmup per set.
The [runner](../../benchmarks/runner/measure.fpas) alternated the order of the two Release compilers and the two inputs.
The second set swapped the compiler arguments. Each compiler used its own installed runtime archive, standard library, output and cache.
The baseline used `b3de105f1`. The candidate used the archive capture changes.
Both sets ran without profiling or archive counters. Windows and WSL ran separately.
Host load varied between sets. Use the paired results to compare compilers on this host.

The table gives the median and range of 24 elapsed times per compiler in milliseconds.
The last column counts pairs in which the candidate took less time.

| Platform | Input | Cache | Baseline | Candidate | Median change | Faster pairs |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Windows | Project | Disabled | 640.1 (631.3–653.1) | 515.5 (507.8–546.8) | −19.5% | 24/24 |
| Windows | Project | Empty | 562.5 (552.1–573.5) | 441.0 (432.3–462.2) | −21.6% | 24/24 |
| Windows | Project | Warm | 154.9 (152.2–162.9) | 104.2 (102.1–106.8) | −32.7% | 24/24 |
| Windows | Source | Disabled | 488.8 (483.9–499.0) | 489.9 (483.2–522.6) | +0.2% | 10/24 |
| Windows | Source | Empty | 414.5 (409.4–447.1) | 415.4 (404.1–428.3) | +0.2% | 11/24 |
| Windows | Source | Warm | 23.4 (20.4–26.0) | 22.8 (20.5–26.3) | −2.6% | 15/24 |
| WSL | Project | Disabled | 725.4 (701.5–782.1) | 537.8 (529.6–549.5) | −25.9% | 24/24 |
| WSL | Project | Empty | 633.3 (621.6–669.4) | 455.6 (445.4–466.2) | −28.1% | 24/24 |
| WSL | Project | Warm | 208.8 (199.4–274.3) | 113.2 (109.3–140.8) | −45.8% | 24/24 |
| WSL | Source | Disabled | 505.6 (495.3–550.7) | 508.7 (500.3–543.6) | +0.6% | 11/24 |
| WSL | Source | Empty | 424.1 (413.5–445.5) | 422.9 (411.1–433.0) | −0.3% | 12/24 |
| WSL | Source | Warm | 5.6 (5.2–7.3) | 5.7 (5.3–6.9) | +1.7% | 9/24 |

All 576 timed builds reported the expected status and passed the checksum check.
The project improved in all 144 pairs. The source results show no consistent slowdown.
The warm project build still took 81.4 ms longer than the source build on Windows and 107.5 ms longer in WSL.
It still loads the SDK index, verifies the archive checksum and resolves the project manifests.

## 3. Measure compiler builds

Run the [compiler edit benchmark](../pascal/program-structure/cli/benchmarks.md#compiler-edit-benchmark) with `--runs 3` for both targets on both platforms.
The benchmark times a single compiler invocation. Keep these results separate from the command budgets.

| Scenario | Target for each project |
| --- | ---: |
| W0, W1 and W2 | < 3 s initially, then < 2 s |
| W3 | Measure both projects. See the separate `gui-gallery` target below. |
| C0 | < 8 s |

1. Measure generic specialization reuse after the cache changes. Check for regressions in W0 and W1.
   First reduce `gui-gallery` W2 and W3 to less than 4 s each. Reduce `fpas` W0 `Finish` to less than 0.8 s.
2. Profile W0 on both targets. Separate source reads, interface decoding, symbol restoration, manifest processing, relocations and executable writes.
3. Compare reusing linked sections with reducing the cost per reused routine.
   Target less than 1.2 s for `Startup+read`, `Check+reuse` and `Backend` combined.
4. Keep local optimizations that save at least 3% of a scenario. Repeat noisy measurements before deciding.

## 4. Reduce compiler memory use

1. Use [compiler profiling](../pascal/program-structure/cli/profiling.md#profile-the-compiler) to measure allocations, ARC time and peak memory during C0.
2. Test flat storage for hash buckets and dead-code work arrays first.
   Then evaluate syntax nodes, SSA instructions and semantic expressions. Change one table at a time.
3. Repeat C0 after each change. Target a reduction of at least 30% in both managed allocations and ARC time.
4. Measure returned records that exceed the [caller storage limits](../pascal/program-structure/compiler/native-layout.md#caller-storage).
   Test higher limits and immutable string fields. Reject changes that slow C0 or break native tests.
5. If C0 still exceeds 16 s, prepare a separate proposal for value records or arenas.
   Obtain approval before changing language semantics.

## Correctness checks

The archive change passed `test --all` on both platforms.

| Platform | Workspace tests passed | CTest checks passed | Builds with the extracted SDK |
| --- | ---: | ---: | ---: |
| Windows x86-64 | 4,076 | 8 | 18 |
| Linux x86-64 in WSL | 4,093 | 8 | 18 |

Both Release builds reproduced the compiler and runtime archive byte for byte.
Each extracted SDK passed three rounds of the six [project and source builds](../pascal/program-structure/cli/benchmarks.md#project-and-source-builds).
Each executable printed `checksum=832040`. Neither SDK created a custom runtime cache.

### Checks for further changes

- Keep [unit caches](../pascal/program-structure/cli/cache.md#native-unit-packages) inside the project or the selected cache directory.
  Reuse caller code only when the imported declarations, layouts, generic bodies, effects and return facts remain valid.
- Compare clean and cached results for generic specializations, contract I/O, parallel execution, return diagnostics and global initialization order.
  Keep [unit cache tests](../../tests/fpas/compiler/conformance/build/unitcache.fpas) for successful programs and matching `check` and `build` failures.
- Check serial and parallel code compatibility before linking a cached unit.
  Avoid enabling atomic ARC throughout the compiler for phases that run on one thread.
- Keep whole-program Release optimization and both [byte comparisons](../pascal/program-structure/build/distribution.md#verification).
  Repeat `test --all` and verify the extracted packages on both platforms after compiler changes.

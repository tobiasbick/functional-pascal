# Build performance

Reduce the time from an edit to a passing regression test to one tenth of the baseline.
Optimize the first compiler edit after [bootstrap](../pascal/program-structure/build/bootstrap.md#verify-a-change).
On Windows, the edit and eight CLI tests took 35.71 s with a fresh development cache and 8.69 s with a warm cache.
These runs started with different cache states. They cannot establish a 10× improvement.

## Status

| Work | Status | Result or next step |
| --- | --- | --- |
| [1. Edit and test cycle](#1-measure-the-edit-and-test-cycle) | Open | Select a baseline that passes the Windows help check. Compare identical edits and cache states on both platforms. |
| [2. SDK and test costs](#2-reduce-sdk-and-test-costs) | Partial | Measure the first development build after bootstrap, SDK publication and standard library assembly. |
| [SDK archive checks](#paired-builds) | Complete | All seven checks passed. Project builds took less time in all 144 pairs. |
| [3. Compiler builds](#3-measure-compiler-builds) | Open | Record C0 and W0–W3 for `fpas` and `gui-gallery` on both platforms. |
| [4. Compiler memory use](#4-reduce-compiler-memory-use) | Open | Measure C0 peak memory and verify the 30% reduction target for both managed allocations and ARC time. |

## Command budgets

Time the complete [build command](../pascal/program-structure/build/bootstrap.md#verify-a-change), including startup and SDK publication.
Use a compatible host unless the scenario calls for empty build outputs.
The recorded times meet two of the seven targets on both platforms.

| Scenario | Target | Windows x86-64 | Linux x86-64 in WSL | Result |
| --- | ---: | ---: | ---: | --- |
| Unchanged local SDK | < 0.5 s | 0.56 s | 0.37 s | Windows exceeds the target. |
| Private compiler edit and SDK update | < 3 s | 6.37 s | — | Windows exceeds the target. Measure WSL. |
| Same edit and `test`, warm cache | < 10 s | 8.69 s | 6.54 s | Both platforms meet the target. |
| Library leaf edit and `test` | < 5 s | — | 5.44–7.05 s | WSL exceeds the target. Measure Windows. |
| Repeat verified `dist` | < 5 s | 1.89 s | 0.50 s | Both platforms meet the target. |
| `dist` after a private compiler edit | ≤ 180 s | 64.07–64.36 s | — | Windows meets the target. Measure WSL. |
| `bootstrap` from empty outputs | < 120 s | — | — | Measure the current sources on both platforms. |

Single values are medians of three warm runs. Ranges cover two runs. A dash means no comparable measurement is available.
The warm compiler tests ran in isolation. Some other runs shared the machine.
A forced bootstrap in a configured tree took 499 s on Windows and 353 s on Linux under load.
The [clean bootstrap measurements](../pascal/program-structure/build/bootstrap-arrays.md#full-bootstrap-times) used a different source revision.
Even the fastest runs exceeded 120 s on both platforms.

## 1. Measure the edit and test cycle

1. Use isolated copies under `.temp-data/` on native Windows and on the Linux filesystem in WSL.
2. Alternate at least three baseline and candidate runs on an idle host. Restore the same source and cache state before each run.
3. Change the [project description](../../src/fpas/compiler/compiler/cli/commands/initproject.fpas). Run `test` directly and count the eight CLI help tests.
4. Check the new description with `bin/fpas init --help` after timing. On Windows, use `bin\fpas.exe`.
5. Edit `MagnitudeSquared` in [Std.Math.Complex](../../src/fpas/std/math/complex.fpas). Time both example checks and all 12 affected tests together.
6. Record the revision, toolchain, job count, test set, median and range. Separate cache creation, warm edits and unchanged runs.
7. Divide the baseline median by the candidate median only for identical work with passing tests.

The edited compiler at baseline `f940e0d09` failed the Windows help check.
Find a working comparison before reporting a 10× improvement. Exclude failed builds from the ratio.

## 2. Reduce SDK and test costs

### Remaining SDK and test work

- Measure which units the first development build compiles again after bootstrap. Check reuse of the host and the SDK archive.
- Separate source discovery, hashing, compiler startup, unit reads and SDK publication. Keep the executable identity exact for build receipts.
- Measure library checking, native code generation and archive assembly separately. Compare the total cost with compiling changed units on demand.
- Compare cached and clean diagnostics after an exported signature change, a deleted unit or an incompatible archive format.
- Extend [test selection](../../cmake/build/selection.cmake) only when the dependency data identifies all affected suites.
  Compare each selection with `test --all` after introducing a known failure. Use the full suite for unknown changes.
- The [build configuration](../../CMakeLists.txt) still uses [bootstrap.fpas](../../src/fpas/compiler/bootstrap.fpas) for Stage 1.
  Follow the [bootstrap performance plan](bootstrap-performance.md) to compare this program with a direct build of the full CLI.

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

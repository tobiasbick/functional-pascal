# Build performance

Reduce the time from an edit to a passing regression test to one tenth of the baseline.
Optimize the first compiler edit after [bootstrap](../pascal/program-structure/build/bootstrap.md#verify-a-change).
On Windows, the edit and eight CLI tests took 35.71 s with a fresh development cache and 8.69 s with a warm cache.

## Command budgets

Time the complete [build command](../pascal/program-structure/build/bootstrap.md#verify-a-change), including startup and SDK publication.
Use a compatible host unless the scenario calls for empty build outputs.

| Scenario | Target | Windows x86-64 | Linux x86-64 in WSL |
| --- | ---: | ---: | ---: |
| Unchanged local SDK | < 0.5 s | 0.56 s | 0.37 s |
| Private compiler edit and SDK update | < 3 s | 6.37 s | — |
| Same edit and `test`, warm cache | < 10 s | 8.69 s | 6.54 s |
| Library leaf edit and `test` | < 5 s | — | 5.44–7.05 s |
| Repeat verified `dist` | < 5 s | 1.89 s | 0.50 s |
| `dist` after a private compiler edit | ≤ 180 s | 64.07–64.36 s | — |
| `bootstrap` from empty outputs | < 120 s | — | — |

Single values are medians of three warm runs. Ranges cover two runs. A dash means no comparable measurement is available.
The warm compiler tests ran in isolation. Some other runs shared the machine.
A forced bootstrap in a configured tree took 499 s on Windows and 353 s on Linux under load.
A clean checkout needs a separate measurement.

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

- Measure which units the first development build compiles again after bootstrap. Check reuse of the host and the SDK archive.
- Separate source discovery, hashing, compiler startup, unit reads and SDK publication. Keep the executable identity exact for build receipts.
- Measure library checking, native code generation and archive assembly separately. Compare the total cost with compiling changed units on demand.
- Compare cached and clean diagnostics after an exported signature change, a deleted unit or an incompatible archive format.
- Extend [test selection](../../cmake/build/selection.cmake) only when the dependency data identifies all affected suites.
  Compare each selection with `test --all` after introducing a known failure. Use the full suite for unknown changes.
- In an empty checkout, time C compilation, Stage 1, the runtime archive, the Release compiler, the standard library and publication separately.
  Use these measurements to select the next bootstrap change.

## 3. Measure compiler builds

Run the [compiler edit benchmark](../pascal/program-structure/cli/benchmarks.md#compiler-edit-benchmark) with `--runs 3` for both targets on both platforms.
The benchmark times a single compiler invocation. Keep these results separate from the command budgets.

| Scenario | Target for each project |
| --- | ---: |
| W0, W1 and W2 | < 3 s initially, then < 2 s |
| W3 | Measure only |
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

- Keep [unit caches](../pascal/program-structure/cli/cache.md#native-unit-packages) inside the project or the selected cache directory.
  Reuse caller code only when the imported declarations, layouts, generic bodies, effects and return facts remain valid.
- Compare clean and cached results for generic specializations, contract I/O, parallel execution, return diagnostics and global initialization order.
  Keep [unit cache tests](../../tests/fpas/compiler/conformance/build/unitcache.fpas) for successful programs and matching `check` and `build` failures.
- Check serial and parallel code compatibility before linking a cached unit.
  Avoid enabling atomic ARC throughout the compiler for phases that run on one thread.
- Keep whole-program Release optimization and both [byte comparisons](../pascal/program-structure/build/distribution.md#verification).
  Repeat `test --all` and verify the extracted packages on both platforms after compiler changes.

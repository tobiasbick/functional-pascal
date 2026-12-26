# Build performance

This proposal sets the path to fast development builds on x86-64 Windows and Linux.
These handbook pages describe the implemented behavior:

- [Build caches](../../pascal/program-structure/cli/cache.md)
- [Unit format](../../pascal/program-structure/build/unit-format.md)
- [Unit objects](../../pascal/program-structure/build/unit-objects.md)
- [Runtime archive](../../pascal/program-structure/build/runtime-archive.md)
- [Compiler bootstrap](../../pascal/program-structure/build/bootstrap.md)

## Goals

| Scenario | Definition | Target |
| --- | --- | ---: |
| W0 | No source change. New output path, so the build receipt does not apply. | Under 2.0 s |
| W1 | Private body edit in a unit that few other units import. | Under 2.0 s |
| W2 | Private body edit in a unit that most other units import. | Under 2.0 s |
| W3 | Edit of an exported signature in a unit that few other units import. | Measure only |
| C0 | Cold build to an empty `--cache-dir`. | Under 8.0 s |

Measure each scenario for `apps/gui-gallery/gui-gallery.fpasproj` (294 units) and `src/fpas/compiler/fpas.fpasproj` (531 units).
Use an intermediate target of 3.0 s for W0 to W2 until Step A6 removes the fixed warm-build cost.

## Measured state

Windows x86-64, `edit-loop-bench --runs 3` median (`min..max`):

| Scenario | `gui-gallery` (after A3-b) | `gui-gallery` (A4 initial) | `fpas` (after A3-b) | `fpas` (A4 initial) |
| --- | ---: | ---: | ---: | ---: |
| W0 | `2,655 ms` (`2,609..2,657`) | `5,857 ms` (`5,347..5,968`) | `5,079 ms` (`4,768..5,410`) | `4,404 ms` (`4,221..4,682`) |
| W1 | `2,807 ms` (`2,759..2,997`) | `4,867 ms` (`4,669..5,784`) | `4,932 ms` (`4,787..6,860`) | `4,423 ms` (`4,326..4,427`) |
| W2 | `13,750 ms` (`13,728..14,356`) | `6,309 ms` (`5,295..6,635`) | `4,871 ms` (`4,862..4,889`) | `4,559 ms` (`4,412..4,696`) |
| W3 | `12,487 ms` (`12,359..14,510`) | `9,423 ms` (`9,281..11,866`) | `4,978 ms` (`4,951..4,997`) | `4,634 ms` (`4,539..6,646`) |
| C0 | `18,429 ms` (`18,423..22,951`) | `22,211 ms` (`19,059..42,773`) | `33,185 ms` (`33,130..34,083`) | `56,079 ms` (`38,358..100,817`) |

Initial Step A4 phases from a file-redirected `--progress=jsonl` run (before the follow-up fixes below):

| Target | Scenario | `Startup+read` | `Check+reuse` | `Flow+save` | `Lower` | `Finish` | `Backend` | Routines reused |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `gui-gallery` | W0 | `797 ms` | `547 ms` | `62 ms` | `94 ms` | `2,906 ms` | `2,219 ms` | `10,411/10,454` |
| `gui-gallery` | W2 | `641 ms` | `484 ms` | `734 ms` | `94 ms` | `3,531 ms` | `1,875 ms` | `10,411/10,454` |
| `gui-gallery` | W3 | `656 ms` | `813 ms` | `4,203 ms` | `94 ms` | `3,187 ms` | `953 ms` | `10,411/10,454` |
| `fpas` | W0 | `1,125 ms` | `672 ms` | `125 ms` | `125 ms` | `1,343 ms` | `1,016 ms` | `10,914/10,979` |
| `fpas` | W1 | `1,125 ms` | `672 ms` | `250 ms` | `125 ms` | `1,344 ms` | `1,047 ms` | `10,914/10,979` |
| `fpas` | W2 | `1,125 ms` | `688 ms` | `266 ms` | `125 ms` | `1,296 ms` | `1,063 ms` | `10,914/10,979` |

In the initial Step A4 run, `gui-gallery` W2/W3 routine reuse rose from `9,661/10,454` to `10,411/10,454` (99.6 percent), and W2 `Flow+save` dropped from `3,234 ms` to `734 ms`.
Three follow-up fixes are now implemented and type-checked in source, pending a fast `verify dev` plus `fpas runtime std-lib` rebuild and re-measurement:
- `FPASSPEC2` `OwnerKey` fast path and prehashed stamps in `objects.fpas` (removes about `2.35 s` of repeated SHA-1 stamp hashing in `gui-gallery` `Finish`).
- Unchanged-owner `TypeIsSpecClean` in `instances.fpas` (removes about `3.4 s` of `MapView` re-checking in `gui-gallery` W3 `Flow+save`).
- Persisted `FlowSummary.HasStartupGlobal` (`PayloadVersion 21`) in `checkcache.fpas` (removes eager lowering of clean units on warm `fpas` builds).

The host varies by about 10 percent between runs. Do not treat smaller differences as results.

## Diagnosis

1. **Step A4 removed generic-edit cascades, and three follow-up fixes remove the remaining `Finish` and W3 overhead.**
   Re-measure after `verify dev` and `fpas runtime std-lib` to confirm `gui-gallery` W2/W3 under `4 s` and `fpas` W0 `Finish` under `0.8 s`.
2. **A fixed cost of more than 2 s remains without any lowering.**
   `Startup+read`, `Check+reuse`, and `Backend` together take `2.2 s` (`gui-gallery` W0) and `2.8 s` (`fpas` W0).
   Steps A1 to A5 did not address these phases. Step A6 does.
3. **Full bootstrap and verification (`verify quick` and `dist`) take 10 to 12 minutes.**
   `fpas-bootstrap` (C11) emits an unoptimized `stage1` binary.
   That slow `stage1` binary then runs whole-program `--release` SSA optimization on the runtime archive (about `5 min`, even when `src/fpas/runtime/` did not change) and on the 531-unit compiler (about `4 min`).
4. **Cold builds depend on compiler throughput.**
   The unit format does not change parsing, checking, lowering, or code generation on a first build. Track B addresses C0.

## Path

| Track | Plan | Scenarios |
| --- | --- | --- |
| A | [Unit-level development builds](unit-linking.md) | W0 to W3 |
| B | [Compiler memory model](compiler-memory.md) | C0, and all phases of W0 to W3 |

Work in this order:

1. **Finish Step A4 measurement:** rebuild with `verify dev` plus `fpas runtime std-lib bin/std/std.fplib` (about `25 s`) and re-run `edit-loop-bench --runs 3`. Target: `gui-gallery` W2 and W3 under `4 s`, `fpas` W0 `Finish` under `0.8 s`.
2. **Bootstrap Stage 1.5 and runtime decoupling:** let `stage1` emit a fast unoptimized native Stage 1.5 compiler before running `--release` passes on the runtime archive and Stage 2 compiler, and skip rebuilding the runtime archive when runtime and ABI inputs did not change. Target: full `verify quick` under `2 min`.
3. **Step A6:** profile and remove the fixed warm-build cost. Target: `Startup+read`, `Check+reuse`, and `Backend` together under `1.2 s`.
4. **Step B1:** flat tables for hot compiler records. Target: C0 at least 30 percent faster.
5. **Step A7:** clean up and verify all steps on x86-64 Linux.

Steps A0 to A3 and A5 are done on Windows x86-64; Step A4 is implemented in source and awaiting re-measurement.
During compiler iteration, use `verify dev` (and `fpas runtime std-lib` only when archive formats change) instead of `verify quick`. Reserve `verify quick` for the final pre-merge check.
After each step, record the new numbers in this page and in the plan of the track.

## Constraints

- **Release builds:** `--release` stays a whole-program build from source. The development unit format does not store compiler IR.
- **Caches:** Keep each cache inside the project or `--cache-dir`. Do not add a shared cache in the user profile.
- **In-process parallel compilation:** Linking `Std.Execution.Tasks` into the compiler makes all ARC operations atomic.
  This made a cold `fpas build --jobs 1` 52 percent slower. Do not try again before the runtime supports serial ARC for single-threaded phases.
- **Windows file writes:** Write checksum-verified cache files with `File.WriteBytes`. `ReplaceBytes` is about 5 times slower for many small files.
- **Local tuning:** Do not continue optimizations that save less than 3 percent of a scenario unless a step needs them.
- **Linux:** Verify each step on x86-64 Linux before you mark it complete.

## Measurement method

- Use [edit-loop-bench](../../../tools/edit-loop-bench/main.fpas) with an isolated `--cache-dir` under `.temp-data/`. See [Step A0](unit-linking.md#step-a0-edit-loop-benchmark).
- For W0, delete the output executable before each run, so the build receipt does not apply.
- Use `--progress=off` for wall time and `--progress=jsonl` for phases. Send `stderr` to a file, not a pipe.
- Use `fpas profile self` for phase and allocation data of an uncached build. See [profiling](../../pascal/program-structure/cli/profiling.md#profile-the-compiler).
- Run each scenario at least three times and record the median and spread (`min..max`).

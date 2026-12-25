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

Measure each scenario for `apps/gui-gallery/gui-gallery.fpasproj` (294 units) and `src/fpas/compiler/fpas.fpasproj` (527 units).

## Measured state

Windows x86-64, published compiler after Step A3-a, isolated `--cache-dir`, `--runs 3` median (`min..max`):

| Scenario | `gui-gallery` (294 units) | `fpas.fpasproj` (531 units) |
| --- | ---: | ---: |
| No-op with build receipt (pre-A1) | `197 ms` | `318 ms` |
| W0 | `4,050 ms` (`3,779..4,052`) | `6,276 ms` (`5,727..10,230`) |
| W1 | `4,654 ms` (`4,034..5,525`) | `6,333 ms` (`6,102..8,055`) |
| W2 | `17,189 ms` (`16,858..17,774`) | `7,347 ms` (`6,176..7,484`) |
| W3 | `15,300 ms` (`15,152..16,282`) | `6,887 ms` (`6,423..6,938`) |
| C0 | `38,169 ms` (`18,663..39,774`) | `39,558 ms` (`38,851..41,270`) |
| `fpas check fpas.workspace` (57 projects, cold, pre-A1) | — | `29,703 ms` |

Edit-loop phase breakdown from [edit-loop-bench](../../../tools/edit-loop-bench/main.fpas) (file-redirected `--progress=jsonl` run, `atMs` deltas):

| Target | Scenario | `Startup+read` | `Check+reuse` | `Flow+save` | `Lower` | `Finish` | `Backend` | Units `chk/reuse` | Routines `reuse/total` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `gui-gallery` | C0 | `812 ms` | `906 ms` | `6,907 ms` | `687 ms` | `22,531 ms` | `1,532 ms` | `122/172` | `10,402/10,454` |
| `gui-gallery` | W0 | `657 ms` | `609 ms` | `47 ms` | `1,375 ms` | `594 ms` | `1,093 ms` | `0/294` | `10,402/10,454` |
| `gui-gallery` | W1 | `641 ms` | `437 ms` | `125 ms` | `1,047 ms` | `703 ms` | `1,235 ms` | `1/293` | `10,402/10,454` |
| `gui-gallery` | W2 | `641 ms` | `453 ms` | `3,359 ms` | `1,047 ms` | `10,484 ms` | `1,422 ms` | `1/293` | `9,661/10,454` |
| `gui-gallery` | W3 | `657 ms` | `593 ms` | `3,422 ms` | `875 ms` | `9,235 ms` | `1,281 ms` | `4/290` | `9,661/10,454` |
| `fpas` | C0 | `2,734 ms` | `4,703 ms` | `10,609 ms` | `469 ms` | `15,516 ms` | `1,297 ms` | `475/56` | `10,739/10,821` |
| `fpas` | W0 | `1,171 ms` | `735 ms` | `94 ms` | `1,531 ms` | `812 ms` | `1,344 ms` | `0/531` | `10,739/10,821` |
| `fpas` | W1 | `1,235 ms` | `1,265 ms` | `297 ms` | `2,094 ms` | `1,297 ms` | `1,484 ms` | `1/530` | `10,739/10,821` |
| `fpas` | W2 | `1,188 ms` | `953 ms` | `250 ms` | `2,484 ms` | `1,735 ms` | `1,953 ms` | `1/530` | `10,738/10,821` |
| `fpas` | W3 | `1,234 ms` | `1,172 ms` | `359 ms` | `2,375 ms` | `1,469 ms` | `1,453 ms` | `3/528` | `10,738/10,821` |

The backend reuses 99.5 percent (`gui-gallery`) and 99.2 percent (`fpas.fpasproj`) of the routines from cached unit objects.
`gui-gallery` W2 edits `src/shared/sections.fpas`, which exports generic functions, so importers still re-validate its instantiations.

## Diagnosis

1. **Warm builds still lower every unit.**
   The unit cache skips machine code generation only.
   Each warm build runs `Declarations.CompileDeclarations` for all units, instantiates generics, and verifies each of more than 10,000 reused routines with canonical string keys.
   Declaration lowering and `Finish` take `1.6 s` (`gui-gallery`) and `2.4 s` (`fpas.fpasproj`).
2. **Step A1 removed the invalidation cascade on non-generic body edits.**
   Previously, `ValidationStamp` included the source digest of every transitive import, so one private body edit invalidated all flow summaries.
   With `InterfaceDigest`, `FlowStamp`, and cached exported flow facts in [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas), `Flow+save` dropped from `4,531 ms` to `141 ms` (`gui-gallery` W1) and from `8,094 ms` to `313 ms` (`fpas` W2, 109 importers).
   `Finish` (`2.7 s` to `4.4 s` on W1/W2) and `Lower` now dominate warm edit builds; Steps A2 to A5 remove that cost.
3. **Cold builds depend on compiler throughput.**
   The unit format does not change parsing, checking, lowering, or code generation on a first build.
   The Step B0 `fpas profile self --sample` runs measured `33.25 M` managed allocations (`4.45 GB`, `18.1 percent` ARC) for `fpas.fpasproj` and `30.64 M` managed allocations (`3.93 GB`, `25.5 percent` ARC) for `apps/gui-gallery`.
4. **Local tuning has reached its limit.**
   The last two tuning rounds saved 5 percent and 3 percent of W0.
   Do not continue small optimizations that save less than 3 percent of a scenario unless an architectural step needs them.

## Path

| Track | Plan | Scenarios |
| --- | --- | --- |
| A | [Unit-level development builds](unit-linking.md) | W0 to W3 |
| B | [Compiler memory model](compiler-memory.md) | C0, and all phases of W0 to W3 |

Work in this order:

1. Measure and harden the baseline: Step A0 (done on Windows) and Step B0 (done on Windows).
2. Stop invalidation cascades for body edits: Step A1 with the [semantic boundary](unit-boundary.md) (done on Windows).
3. Apply the Step 3 type interning and `Generics.Substitute` pass (done on Windows; `gui-gallery` allocations `-5.9%`, `fpas` `activeMs` `-4.6%`).
4. Fix the exact-mode `fpas profile self` timeout (`FP0002`) (done on Windows; exact top lists recorded in [compiler-memory.md](compiler-memory.md)).
5. Continue Track A (Step A2 done, Step A3-a done; Steps A3-b to A6 remain) and Track B (Steps B1 to B3: flat tables, wider caller storage, and a value-record proposal if needed).

After each step, record the new numbers in the plan of the track and in the tables on this page.

## Constraints

- **Release builds:** `--release` stays a whole-program build from source. The development unit format does not store compiler IR.
- **Caches:** Keep each cache inside the project or `--cache-dir`. Do not add a shared cache in the user profile.
- **In-process parallel compilation:** Linking `Std.Execution.Tasks` into the compiler sets the global parallel flag and makes all ARC operations atomic.
  This made a cold `fpas build --jobs 1` 52 percent slower and `fpas check fpas.workspace` 115 percent slower.
  The backend also reads mutable globals such as `Code.ActiveProgram` from tasks.
  Do not try again before the runtime supports serial ARC for single-threaded phases.
- **Windows file writes:** Write checksum-verified cache files with `File.WriteBytes`.
  `ReplaceBytes` copies the DACL and renames the file, which takes about 5 times longer for many small files.
- **Linux:** Verify each step on x86-64 Linux before you mark it complete.

## Measurement method

- Use an isolated `--cache-dir` under `.temp-data/`.
- For W0, delete the output executable before each run, so the build receipt does not apply.
- Use `--progress=off` for wall time and `--progress=jsonl` for phases. Send `stderr` to a file with `cmd /c` on Windows to get unwrapped JSON Lines.
- Use `fpas profile self` for phase and allocation data of an uncached build. See [profiling](../../pascal/program-structure/cli/profiling.md#profile-the-compiler).
- Run each scenario at least three times and record the median and spread (`min..max`).
- Redirect `--progress=jsonl` `stderr` to a file instead of a pipe so progress output does not distort backend timing.

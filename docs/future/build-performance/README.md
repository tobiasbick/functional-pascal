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

Windows x86-64, published compiler after Step A5, isolated `--cache-dir`, `--runs 3` median (`min..max`):

| Scenario | `gui-gallery` (294 units) | `fpas.fpasproj` (531 units) |
| --- | ---: | ---: |
| No-op with build receipt (pre-A1) | `197 ms` | `318 ms` |
| W0 | `3,776 ms` (`3,584..4,263`) | `6,520 ms` (`5,296..8,557`) |
| W1 | `3,803 ms` (`3,743..4,313`) | `5,891 ms` (`5,806..7,068`) |
| W2 | `16,420 ms` (`16,254..17,445`) | `5,991 ms` (`5,762..6,496`) |
| W3 | `14,534 ms` (`14,444..14,752`) | `6,083 ms` (`6,008..11,668`) |
| C0 | `19,911 ms` (`19,752..20,874`) | `36,367 ms` (`35,849..36,397`) |
| `fpas check fpas.workspace` (57 projects, cold, pre-A1) | — | `29,703 ms` |

Edit-loop phase breakdown from [edit-loop-bench](../../../tools/edit-loop-bench/main.fpas) (file-redirected `--progress=jsonl` run, `atMs` deltas):

| Target | Scenario | `Startup+read` | `Check+reuse` | `Flow+save` | `Lower` | `Finish` | `Backend` | Units `chk/reuse` | Routines `reuse/total` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `gui-gallery` | C0 | `781 ms` | `922 ms` | `4,188 ms` | `406 ms` | `12,719 ms` | `906 ms` | `122/172` | `10,402/10,454` |
| `gui-gallery` | W0 | `641 ms` | `437 ms` | `47 ms` | `1,156 ms` | `578 ms` | `922 ms` | `0/294` | `10,402/10,454` |
| `gui-gallery` | W1 | `640 ms` | `438 ms` | `140 ms` | `1,125 ms` | `719 ms` | `922 ms` | `1/293` | `10,402/10,454` |
| `gui-gallery` | W2 | `656 ms` | `453 ms` | `3,469 ms` | `1,062 ms` | `9,844 ms` | `984 ms` | `1/293` | `9,661/10,454` |
| `gui-gallery` | W3 | `640 ms` | `500 ms` | `3,000 ms` | `797 ms` | `8,688 ms` | `937 ms` | `4/290` | `9,661/10,454` |
| `fpas` | C0 | `2,688 ms` | `4,968 ms` | `11,079 ms` | `546 ms` | `19,625 ms` | `1,188 ms` | `475/56` | `10,762/10,844` |
| `fpas` | W0 | `1,187 ms` | `875 ms` | `78 ms` | `1,828 ms` | `829 ms` | `1,078 ms` | `0/531` | `10,762/10,844` |
| `fpas` | W1 | `1,172 ms` | `734 ms` | `219 ms` | `1,687 ms` | `1,235 ms` | `1,078 ms` | `1/530` | `10,762/10,844` |
| `fpas` | W2 | `1,203 ms` | `750 ms` | `234 ms` | `1,609 ms` | `1,297 ms` | `1,032 ms` | `1/530` | `10,761/10,844` |
| `fpas` | W3 | `1,312 ms` | `1,782 ms` | `484 ms` | `2,797 ms` | `1,562 ms` | `1,125 ms` | `3/528` | `10,761/10,844` |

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
5. Continue Track A (Step A2 done, Step A3-a done, Step A5 implemented; Steps A3-b, A4, and A6 remain) and Track B (Steps B1 to B3: flat tables, wider caller storage, and a value-record proposal if needed).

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

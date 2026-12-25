# Unified unit package plan

This proposal describes a step-by-step path toward a Turbo Pascal / Free Pascal style unit format (`.fpunit`) and library archive (`.fplib`).
Use [Build performance overhaul](README.md) for the measured baseline and blockers.
Use [Unit format](../../pascal/program-structure/build/unit-format.md), [Unit objects](../../pascal/program-structure/build/unit-objects.md), [Runtime archive](../../pascal/program-structure/build/runtime-archive.md), and [Build caches](../../pascal/program-structure/cli/cache.md) for implemented behavior.

## Current status

Implemented on `main` through Step 6c (`73df17a0a`):

- Removed the shared user-profile object cache (`%LOCALAPPDATA%` / `$XDG_CACHE_HOME` / `FPAS_SHARED_CACHE_DIR`).
- Replaced local `.unit-1`, `.body-1`, and `objects/*.fpobj` files with one `.fpunit` (`FPASUNT1`) per unit in the project cache.
- Built `bin/std/std.fplib` (`FPASLIB1`, `28.1 MB`) directly from source and removed `std.index`, `std.units`, and `<target>.fpstd` from `bin/std/`.
- Added `CodeStamp` so private non-generic body edits keep callers' `SectionCode` reusable.
- Matched `FlagSerialOnly` and `FlagNoTailCalls` by program parallel mode during lowering and linking, flattened `UnitObject.RoutineObject.Links` to an unboxed `array of int64`, and removed quadratic allocations from interface restore, type interning, discovery, and declaration setup.

| Metric (Windows x86-64, isolated `--cache-dir`) | Step 0 baseline | Current (Step 6c) | Change | Target |
| --- | ---: | ---: | ---: | ---: |
| `apps/gui-gallery` warm (`--progress=off`, new exe) | `8,139 ms` | **`3,440 ms`** (no-op `197 ms`) | **`-57.7%`** | `< 2,000 ms` |
| `apps/gui-gallery` cold to empty cache | `31,064 ms` | **`17,288 ms`** | **`-44.3%`** | `< 8,000 ms` |
| `fpas.fpasproj` warm (`--progress=off`, new exe) | `8,989 ms` | **`5,091 ms`** (no-op `318 ms`) | **`-43.4%`** | `< 2,000 ms` |
| `fpas.fpasproj` cold to empty cache | `42,842 ms` | **`30,035 ms`** | **`-29.9%`** | `< 8,000 ms` |
| `fpas check fpas.workspace` (57 projects, cold) | `54,688 ms` | **`29,703 ms`** | **`-45.7%`** | — |

## Motivation (before `.fpunit` and `.fplib`)

Before this plan, FPAS shipped separate prebuilt standard-library files (`std.index`, `std.units`, `<target>.fpstd`, and `runtime/<target>.fpar`).
Local caching split each unit across three separate files: `.unit-1`, `.body-1`, and `.fpobj`.

A unified format can solve two specific problems shown in [Build performance overhaul](README.md):

- **Cold cache writes on Windows:** Writing `.unit-1`, `.body-1`, and `.fpobj` adds `+12.52 s` to `fpas check fpas.fpasproj`, `+16.75 s` to `fpas build fpas.fpasproj`, and `+17.63 s` to `fpas check fpas.workspace`.
- **File-system sprawl:** `fpas cache show` scans 35,656 `.fpobj` files (284.8 MB).

A unified format alone does not eliminate two other costs shown in [Build performance overhaul](README.md):

- **Warm dev build fixed cost:** On `fpas.fpasproj` (526 units, new output), `read + reuse + flow` takes `1.58 s`, while the total build takes `8.0 s` to `11.1 s`.
- **Cold uncached compile cost:** Parsing (`2.68 s`), semantics (`7.82 s`), lowering (`6.84 s`), and code generation (`4.48 s`) still run on a first compile because compiler records allocate on the managed heap and ARC accounts for `16.5 percent`.

## Step 0: Measure the warm dev build breakdown

Before changing cache formats, split the warm dev build time across the stages in `CompileProgram` in [native.fpas](../../../src/fpas/compiler/compiler/output/native.fpas).

1. Run warm dev builds for `fpas.fpasproj` and `apps/gui-gallery` with a new output path. Store logs under `.temp-data/`.
2. Record elapsed time separately for:
   - `Analysis.CheckNativeTarget` (`semantics`)
   - `PrepareDevObjects` (loading and indexing `.fpstd` and `.fpobj`)
   - `Driver.CheckedTarget.Accept` and `Lower.Program` (`lowering`)
   - optimization, code generation, and linking
   - `SaveDevObjects`
3. Use the measurements as a gate:
   - If most of the remaining `6.4 s` to `9.5 s` is in `CheckNativeTarget`, `PrepareDevObjects`, or `SaveDevObjects`, continue with Steps 1 through 4.
   - If most of the time is in `Lower.Program` or backend phases, include that bottleneck in the prototype scope before migrating local caches.

### Step 0 results (Windows x86-64, isolated `--cache-dir`)

Measured with `bin/fpas.exe` against a fresh local `--cache-dir` under `.temp-data/step0/` and a new output path per run.
The first runs without `--cache-dir` hit a stale, non-writable `%LOCALAPPDATA%\fpas\cache\objects` directory (newest file 14:26, compiler 21:20, stdlib 22:01) and reused only `std`.

| Metric | `apps/gui-gallery` (294 units) | `src/fpas/compiler/fpas.fpasproj` (527 units) |
| --- | ---: | ---: |
| Cold to empty cache (`--progress=off`) | `31,064 ms` (123 `.fpobj`) | `42,842 ms` (471 `.fpobj`) |
| Warm dev (`--progress=off`) | `8,139 ms` | `8,989 ms` |
| Warm dev (`--progress=jsonl`) | `8,301 ms` (`command.finished` `8,140 ms`) | `9,603 ms` (`command.finished` `9,407 ms`) |
| Routine reuse (`native.routine.reused` / `native.routine`) | `10,355 / 10,407` (**99.5%**) | `10,140 / 10,221` (**99.2%**) |
| Stdlib-only reuse baseline (no local `.fpobj`) | `12,812 ms` (`4,333` reused) | `24,937 ms` (`1,732` reused) |

Breakdown of the warm `--progress=jsonl` runs (`atMs` deltas):

| Phase | `apps/gui-gallery` | `fpas.fpasproj` |
| --- | ---: | ---: |
| Startup (`0` to `read`) | `109 ms` (`1.3%`) | `297 ms` (`3.2%`) |
| `read` | `297 ms` (`3.6%`) | `453 ms` (`4.8%`) |
| Gap (`read` to `reuse`) | `188 ms` (`2.3%`) | `329 ms` (`3.5%`) |
| `reuse` | `484 ms` (`5.9%`) | `812 ms` (`8.6%`) |
| `lower` (declarations) | `344 ms` (`4.2%`) | `719 ms` (`7.6%`) |
| `finish` (`FinishEmission` + `Bc.NativeProgram` + `SaveDevObjects`) | **`5,093 ms` (`62.6%`)** | **`5,422 ms` (`57.6%`)** |
| Backend pre-emit (`target.emitting` to `native.routine`) | `610 ms` (`7.5%`) | `469 ms` (`5.0%`) |
| Routine emit and link | `890 ms` (`10.9%`) | `719 ms` (`7.6%`) |
| PE32+ write and finish | `125 ms` (`1.5%`) | `125 ms` (`1.3%`) |

**Gate outcome:** The second branch triggered.
Even with 99.2% to 99.5% native routine reuse, **`finish` dominates warm dev builds (`5.1 s` to `5.4 s`)**.
Merging `.unit-1`, `.body-1`, and `.fpobj` into `.fpunit` must also skip per-routine prebuilt matching and generic specialization work for valid cached units.

### Step 0b results (`finish` split, dev-built instrumented compiler)

Measured with a temporary dev-built compiler (`.temp-data/step0b/fpas-step0b.exe`, no `--release`) and matching `std.units` and `windows-x86_64.fpstd` bundles in `.temp-data/step0b/std/`.
Because the instrumented compiler was built without `--release`, absolute times run slower than `bin/fpas.exe` (especially `fpas.fpasproj`), while the split between sub-phases isolates the real work.

| Sub-phase | `apps/gui-gallery` cold | `apps/gui-gallery` warm | `fpas.fpasproj` cold | `fpas.fpasproj` warm |
| --- | ---: | ---: | ---: | ---: |
| `Specs.CompileAll` (3 rounds) | `9,437 ms` | **`3,656 ms`** | `3,578 ms` | **`4,141 ms`** |
| `Deferred.Drain` | `1,469 ms` | **`1,188 ms`** | `8,172 ms` | **`9,859 ms`** |
| `Reflection.Finish` | `0 ms` | `0 ms` | `0 ms` | `0 ms` |
| `Context.Reset` | `0 ms` | `0 ms` | `0 ms` | `0 ms` |
| `Bc.NativeProgram` | `281 ms` | `188 ms` | `453 ms` | `312 ms` |
| `SaveDev` (`scan` / `stdLoad` / `saveMissing`) | `0 / 0 / 14,141 ms` | `0 / 0 / 0 ms` | `15 / 0 / 17,891 ms` | `16 / 0 / 0 ms` |
| Total wall time (warm) | — | `9,330 ms` | — | `21,218 ms` |

Key findings from [specializations.fpas](../../../src/fpas/compiler/compiler/lowering/specializations.fpas) and [deferred.fpas](../../../src/fpas/compiler/compiler/lowering/deferred.fpas):

- `Reflection.Finish`, `Context.Reset`, `Bc.NativeProgram` (`188 ms` to `312 ms`), and warm `SaveDev` (`0 ms` to `16 ms`) are not warm bottlenecks.
- **`Specs.CompileAll` and `Deferred.Drain` account for almost all of `finish`.**
- In `Specs.CompileAll`, generic records have no prebuilt skip (`CompileRecord` always runs), `GenericFunctions` grows with array concatenation (`GenericFunctions := GenericFunctions + [...]`), and `Prebuilt.TrySkipGeneric` checks canonical keys per routine specialization.
- In `Deferred.Drain`, every reachable concrete routine runs `Prebuilt.TrySkipConcrete` and verifies string keys for all outgoing relocations.
- On cold builds, `SaveDev.saveMissing` alone costs `14.1 s` (`gui-gallery`) and `17.9 s` (`fpas.fpasproj`).

## Step 1: Decide the semantic boundary

See [Semantic boundary for `.fpunit`](unit-boundary.md) for the concrete compiler-grounded design (two-hash `InterfaceDigest`/`BodyDigest`, exported flow facts, local contracts, cached generic record layouts, and unit-level trust).

Define the invalidation contract for development builds before freezing the file layout:

- **Interface fingerprint:** Decide whether a change to a private unit body leaves callers valid in development builds (Turbo Pascal / Free Pascal rule).
- **Effects and return facts:** Decide whether to freeze effect and return facts inside the unit interface instead of propagating them across the whole program on every build.
- **Contracts and generics:** Specify what metadata `requires` and `ensures` contracts, closures, nested routines, and generic templates must store in the unit file.
- **Release builds:** Keep `--release` whole-program optimization separate from the development unit format, either rebuilding from source or adding an IR section later.

## Step 2: Design the `.fpunit` format and `.fplib` container

See [Binary format for `.fpunit` and `.fplib`](../../pascal/program-structure/build/unit-format.md) for the implemented headers, section table, embedded archive layout, and validation rules.

Reuse the existing data structures in [stdunits.fpas](../../../src/fpas/compiler/compiler/workspace/stdunits.fpas) and [unitobject.fpas](../../../src/fpas/compiler/compiler/ssa/unitobject.fpas) instead of inventing unrelated encodings.

Each `.fpunit` payload has a header and three sections:

| Section | Loading | Contents |
| --- | --- | --- |
| Header | Eager | Magic, format version, target, compiler digest, interface CRC, and body CRC |
| Interface | Eager | Exported symbols, types, signatures, effect and return facts, and contracts |
| Native code | Lazy | Existing `UnitObject.Bundle` data: machine code, strings, type keys, globals, C imports, and relocations |
| Template and body | On demand | Compact AST or checked body for generics, inlining, diagnostics, and full re-checks |

A `.fplib` archive wraps a table of contents and one slice per unit for a library or the standard library.
Keep `runtime/<target>.fpar` separate because it already serves as a static, demand-linked runtime archive.

## Step 3: Prototype the standard library archive (`std.fplib`)

Start with the standard library because it is read-only during ordinary builds and avoids local invalidation and Windows write contention.

1. Merge `std.index`, `std.units`, and `<target>.fpstd` into one `std.fplib` archive.
2. Decode only the table of contents and requested interface slices on startup.
3. Slice native code and template/body sections only when lowering requests them.
4. Benchmark `apps/gui-gallery` and `fpas.fpasproj` against the Step 0 baseline.

### Step 3a/3b status (codec and packer implemented)

Implemented units and command:

- [fpunit.fpas](../../../src/fpas/compiler/compiler/workspace/fpunit.fpas): `FPASUNT1` encoder, header validator, `ImportsMatch`, and lazy section slicer.
- [fplib.fpas](../../../src/fpas/compiler/compiler/workspace/fplib.fpas): `FPASLIB1` encoder, archive index validator, manifest slicer, and embedded `.fpunit` slicer.
- [stdlib.fpas](../../../src/fpas/compiler/compiler/output/stdlib.fpas): `fpas runtime std-lib OUTPUT` packer merging `std.index`, `std.units`, and `<target>.fpstd`.
- [fpunit.fpas](../../../tests/fpas/compiler/unit/fpunit.fpas): roundtrip, embedded slicing, `ImportsMatch`, and corrupt-checksum tests (`3 passed, 0 failed`).

Packing `bin/std/` on Windows x86-64:

| Artifact | Size (bytes) |
| --- | ---: |
| `std.index` | `31,776` |
| `std.units` | `14,889,286` |
| `windows-x86_64.fpstd` | `13,104,141` |
| Sum (3 files) | `28,025,203` |
| `std.fplib` (1 file, packed in `1,226 ms`) | `28,143,420` (`+118,217`, `+0.42%`) |

Next slice (**Step 3c**): wire `std.fplib` into `CheckCache` and `StdArchive` readers (lazy loading + unit-level trust without per-routine `SigKey` matching) and benchmark `apps/gui-gallery` and `fpas.fpasproj`.

### Step 3c status (reader integration verified, standalone `std.fplib` benchmarked)

Integrated `FpLib.OpenStd` (opened once per process) with fallback to the three existing files:

- [fplib.fpas](../../../src/fpas/compiler/compiler/workspace/fplib.fpas): `OpenStd`, `LookupInterfaceByPath`, `SliceRange`, and `SliceUnitSection`.
- [store.fpas](../../../src/fpas/compiler/compiler/workspace/store.fpas): decodes `SdkIndex` from `FpLib.SliceManifest` when `std.fplib` is present.
- [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas): loads Section `0` (`Interface`) and lazy Section `3` (`Body`) slices from `std.fplib`.
- [stdarchive.fpas](../../../src/fpas/compiler/compiler/output/stdarchive.fpas): loads Section `1` (`Code`) bundles from `std.fplib`.

Measured with release-built `.temp-data/step3c/fpas-step3c.exe` after deleting `std.index`, `std.units`, and `windows-x86_64.fpstd` from `.temp-data/step3c/std/` (leaving only `std.fplib`):

| Metric | `apps/gui-gallery` (Step 0) | `apps/gui-gallery` (`std.fplib` only) | `fpas.fpasproj` (Step 0, 527 units) | `fpas.fpasproj` (`std.fplib` only, 530 units) |
| --- | ---: | ---: | ---: | ---: |
| Cold to empty cache (`--progress=off`) | `31,064 ms` | **`21,496 ms`** (`-30.8%`) | `42,842 ms` | **`36,238 ms`** (`-15.4%`) |
| Warm dev (`--progress=off`) | `8,139 ms` | **`6,000 ms`** (`-26.3%`) | `8,989 ms` | `9,815 ms` |
| Warm dev (`command.finished`, `jsonl`) | `8,140 ms` | **`6,266 ms`** (`-23.0%`) | `9,407 ms` | `9,594 ms` |
| `finish` span (`jsonl`) | `5,093 ms` | **`3,656 ms`** (`-28.2%`) | `5,422 ms` | `5,671 ms` |
| Routine reuse (`reused / live`) | `10,355 / 10,407` (`99.5%`) | `10,355 / 10,407` (`99.5%`) | `10,140 / 10,221` (`99.2%`) | `10,217 / 10,298` (`99.2%`) |

`std.fplib` alone reproduces full `99.2%` to `99.5%` routine reuse without any of the three legacy files.
Warm `finish` time remains the main blocker (`3.7 s` on `gui-gallery`, `5.7 s` on `fpas.fpasproj`) because `Specs.CompileAll` and `Deferred.Drain` still run per-routine matching and unconditional `CompileRecord`.

### Step 3d status (`ArrayList` queues and `cmake/bootstrap.cmake`)

- Replaced O(n^2) array concatenation for `GenericRecords` and `GenericFunctions` in [specializations.fpas](../../../src/fpas/compiler/compiler/lowering/specializations.fpas) with `ArrayList.Buffer`.
- Re-benchmarked release `.temp-data/step4/fpas-opt.exe` with standalone `std.fplib`:
  - `apps/gui-gallery` warm (`--progress=off`): `5,956 ms` (`jsonl` `command.finished` `6,062 ms`, `finish` `3,593 ms`, routine link `469 ms`).
  - `fpas.fpasproj` warm (`--progress=off`): `9,446 ms` (`jsonl` `command.finished` `10,203 ms`, routine link `515 ms`).
- Added `std/std.fplib` generation to [bootstrap.cmake](../../../cmake/bootstrap.cmake) using `fpas runtime std-lib` (the three legacy files remain temporarily until `std-lib` builds directly from source).

## Step 4: Replace local unit caches with `.fpunit`

After `std.fplib` meets its verification and performance gates, migrate local unit caching.

1. Replace `.unit-1`, `.body-1`, and `.fpobj` writes in [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas) and [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas) with one `.fpunit` file per unit (or one `.fplib` archive per project).
2. Remove redundant Windows file replacement work (the `ReplaceBytes` path performs DACL copy and rename per file).
3. Verify cold cache write overhead, warm dev build time, and cache entry count on Windows and Linux.
4. Confirm that `fpas cache show` and `fpas cache clear` handle the unified format cleanly.

### Step 4a status (`PublishCache` direct write and `.fpunit` policy classification)

- Simplified `PublishCache` in [cache.fpas](../../../src/fpas/compiler/compiler/workspace/cache.fpas) to call `File.WriteBytes` directly (removes `Fs.Stat` and `ReplaceBytes` DACL copy/rename overhead for checksum-verified cache entries).
- Added `.fpunit` recognition as `ArtifactKind.UnitCheck` in [policy.fpas](../../../src/fpas/compiler/compiler/workspace/cache/policy.fpas).
- Measured with release `.temp-data/step4a/fpas-4a.exe` and standalone `std.fplib`:
  - `apps/gui-gallery` cold to empty cache: `20,298 ms` (down from `31,064 ms` Step 0 baseline, `-34.7%`; warm `5,970 ms`).
  - `fpas.fpasproj` cold to empty cache: `34,070 ms` (down from `42,842 ms` Step 0 baseline, `-20.5%`; warm `10,188 ms`).
- Verified `UnitCache` (`20 passed, 0 failed`) and `Cache` (`38 passed, 0 failed`).

Next slices: **Step 4b** (write local `.unit-1` + `.body-1` as one `.fpunit` in `checkcache.fpas`), then **Step 4c** (attach `SectionCode` and `SectionSpecs` into the same `.fpunit` and retire local `objects/*.fpobj`).

### Step 4b status (local `.unit-1` and `.body-1` merged into `.fpunit`)

- Replaced separate `.unit-1` and `.body-1` local writes in [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas) with one `.fpunit` (`FPASUNT1`) file holding Section `0` (`Interface`) and Section `3` (`Body`), written through `Artifacts.SaveBytes` (`PublishCache` -> `File.WriteBytes`).
- Updated [unitcache.fpas](../../../tests/fpas/compiler/conformance/build/unitcache.fpas) and [queryindex.fpas](../../../tests/fpas/compiler/conformance/query/queryindex.fpas) to assert `.fpunit` entries.
- Measured with release `.temp-data/step4b/fpas-4b.exe` and standalone `std.fplib`:
  - `apps/gui-gallery`: warm **`5,555 ms`** (down from `8,139 ms` Step 0 baseline, **`-31.8%`**), cold `21,852 ms`, cache has **`122 .fpunit`, `0 .unit-1`, `0 .body-1`**, `121 .fpobj`.
  - `fpas.fpasproj`: warm **`8,244 ms`** (down from `8,989 ms` Step 0 baseline, **`-8.3%`**), cold `50,480 ms` (single-run variance), cache has **`474 .fpunit`, `0 .unit-1`, `0 .body-1`**, `472 .fpobj`.

### Step 4c status (single `.fpunit` per local unit, `objects/` retired)

- Stored `SectionCode` inside each local unit's `.fpunit` package in [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas) (preserving existing header and sections on update) and preserved existing `SectionCode` during flow-summary saves in [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas).
- Updated [unitcache.fpas](../../../tests/fpas/compiler/conformance/build/unitcache.fpas) and [cache.md](../../pascal/program-structure/cli/cache.md) to reflect the single-file cache without `objects/`.
- Published `bin/fpas.exe` (SHA-256 `6b744ec84a132b4e1d23ce50bf337904be4368adc70c591e98c7068993afaa8a`) and `bin/std/std.fplib` with `verify.cmd quick` (`57/57` checked in `29,922 ms`, down from `54,688 ms`).

| Metric | Step 0 baseline | Step 4c (1 `.fpunit` + `std.fplib` + `WriteBytes`) | Change |
| --- | ---: | ---: | ---: |
| `apps/gui-gallery` cold to empty cache | `31,064 ms` | **`17,807 ms`** | **`-42.7%`** |
| `apps/gui-gallery` warm (`--progress=off`) | `8,139 ms` | **`5,389 ms`** (`jsonl` `5,531 ms`, `10,355/10,407` reused) | **`-33.8%`** |
| `fpas.fpasproj` cold to empty cache | `42,842 ms` | **`30,231 ms`** | **`-29.4%`** |
| `fpas.fpasproj` warm (`--progress=off`) | `8,989 ms` | **`8,578 ms`** (`jsonl` `8,407 ms`, `10,245/10,326` reused) | **`-4.6%`** |
| `fpas check fpas.workspace` (57 projects) | `54,688 ms` | **`29,922 ms`** | **`-45.3%`** |

Cache directories contain zero `.unit-1`, zero `.body-1`, and no `objects/` subdirectory (`gui-gallery`: `122 .fpunit`; `fpas.fpasproj`: `474 .fpunit`).
Verified `FpUnit` (`3 passed, 0 failed`) and `Cache` (`38 passed, 0 failed`).

### Step 4d status (header-only local reload and empty-dep skip)

- Added `FpUnit.OpenHeader` in [fpunit.fpas](../../../src/fpas/compiler/compiler/workspace/fpunit.fpas) and switched `LoadLocalBundle` in [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas) to skip re-checksumming untouched `SectionBody` bytes (`UnitObject.Decode` validates `SectionCode`'s own checksum).
- Skipped empty `array.CreateFilled(0, '')` allocations in `ObjectLink.RoutineDeps` ([link.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas)).
- Published `bin/fpas.exe` (SHA-256 `c050a4afa7a001a4ec119dc583d66dea49abf0140aa65a5d1bd46d77f76ec485`) with `verify.cmd quick` (`57/57` checked).
- Measured with the published compiler:
  - `apps/gui-gallery`: warm **`5,369 ms`** (Step 0 `8,139 ms`, **`-34.0%`**), cold `18,691 ms` (Step 0 `31,064 ms`, **`-39.8%`**).
  - `fpas.fpasproj`: cold **`29,605 ms`** (Step 0 `42,842 ms`, **`-30.9%`**), warm `8,742 ms` (Step 0 `8,989 ms`).
- Verified `FpUnit` (`3 passed, 0 failed`) and `Cache` (`38 passed, 0 failed`).
- **Conclusion:** Incremental cleanups reached their floor. Crossing `< 2.0 s` warm requires the Step 5 architectural changes (unit-level `(UnitIndex, SlotIndex)` linking without per-routine `Prebuilt` verification, two-hash `InterfaceDigest`/`BodyDigest` invalidation, and arena/value-record allocation in the compiler).

### Step 5a status (`CodeStamp` — private body edits keep callers' native code reusable)

- Added `CodeStamp` on `Model.UnitSemantics` ([model.fpas](../../../src/fpas/compiler/compiler/semantic/model.fpas)).
- Computed `CodeStamp` in [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas) from `SourceDigest`, `Dependencies`, and imported `ExportCodeDigest` values (`InterfaceHash` when an import exports no generics, `ValidationStamp` when an import exports a generic routine or generic record method).
- Switched local `.fpunit` `SectionCode` keying in [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas) from `ValidationStamp` to `CodeStamp` (transitive `Host I/O` and `ContractIo` checks still use `ValidationStamp`).
- Strengthened `ReusesDevUnitObjectsAndInvalidatesOnBodyEdit` in [unitcache.fpas](../../../tests/fpas/compiler/conformance/build/unitcache.fpas) to assert `"event":"native.routine.reused","command":"build","name":"Consumer.Read"` after editing `Lib`'s private body.
- Published `bin/fpas.exe` (SHA-256 `f56b1f9aa8ff7d24e746754516b402cb190d3b261743eaa23bfbe172b9f4e09e`) with `verify.cmd quick` (`57/57` checked in `29,906 ms`).
- Verified `FpUnit` (`3 passed, 0 failed`) and `Cache` (`38 passed, 0 failed`, including `UpdatesTransitiveEffectsWithoutCheckingTheConsumerBody`).

### Step 5b status (warm `Prebuilt` profile breakdown)

Measured with a temporary release-built profiler (`.temp-data/step5b/fpas-5b.exe`, reverted after measuring) and standalone `std.fplib`:

| Bucket (warm build) | `apps/gui-gallery` (`finish` ~`3,156 ms`) | `fpas.fpasproj` (`finish` ~`4,813 ms`) |
| --- | ---: | ---: |
| Concrete / generic calls | `2,451` / `5,662` | `6,458` / `4,973` |
| `sigKey` (`SignatureWithModes` + `LiveTypeKey`) | `344 ms` | `233 ms` |
| `lookup` (`AllLocalLoaded` + `RoutineDeps`) | `484 ms` | `780 ms` |
| `scalars` (`SyncLiveTypes`, globals, C imports) | `16 ms` | `221 ms` |
| `callees` (`EnsureLiveRoutine` + `PlanLocalHelper`) | `407 ms` (`localHelper` `204 ms`) | `263 ms` (`localHelper` `0 ms`) |
| **Total inside `Prebuilt`** | **`1,251 ms`** | **`1,497 ms`** |
| **Remaining in `finish` (outside `Prebuilt`)** | **`~1,905 ms`** | **`~3,316 ms`** |

Key conclusion:

- Even deleting **all** of `Prebuilt` would only recover `1.25 s` (`gui-gallery`) to `1.50 s` (`fpas.fpasproj`).
- Over **60% of `finish`** sits **outside `Prebuilt`** inside `Specs.CompileAll` and `Deferred.Drain` (instantiating 5,000+ generic routines and record layouts, `BindTypeArguments`, `TypeSyntax.HeadingFor`, `RestoreGenericSource`, and lowering the remaining missed routines).
- Closing the gap to `< 2.0 s` warm requires:
  1. **Direct unit-level linking** from `.fpunit` `SectionCode` and `SectionSpecs` (bypassing generic template re-instantiation for unchanged units).
  2. **Compact compiler allocation** (arena or value-type records in place of heap-allocated compiler records and the `16.5%` ARC share).
  3. Building `std.fplib` directly from source in `cmake/bootstrap.cmake` so the three legacy `std` files can be removed.

### Step 5c status (`std.fplib` built directly from source, legacy `std` files removed from `bin/std/`)

- Added `BuildWithDigest` in [stdunits.fpas](../../../src/fpas/compiler/compiler/analysis/stdunits.fpas) and [stdarchive.fpas](../../../src/fpas/compiler/compiler/output/stdarchive.fpas) so [stdlib.fpas](../../../src/fpas/compiler/compiler/output/stdlib.fpas) builds `std.fplib` directly from `std/` sources in one `fpas runtime std-lib` invocation.
- Updated [bootstrap.cmake](../../../cmake/bootstrap.cmake) to remove `std.index`, `std.units`, and `<target>.fpstd` from `bin/std/` and ship only `std/std.fplib` (`28,143,420` bytes instead of ~`56 MB` across four files).
- Updated [unit-objects.md](../../pascal/program-structure/build/unit-objects.md), [bootstrap.md](../../pascal/program-structure/build/bootstrap.md), [sdkcache.fpas](../../../tests/fpas/compiler/conformance/build/sdkcache.fpas), and [installedsdk.fpas](../../../tests/native/toolchain/installedsdk.fpas).
- Published `bin/fpas.exe` (SHA-256 `96c0f5337f112407c76118a72a5e23862908463ee56dbca50bb4028ddb2388e5`) with `verify.cmd quick` (`57/57` checked).

### Step 6a status (parallel-mode-aware prebuilt matching in lowering and `ObjectLink`)

Profiling the remaining non-`Prebuilt` time in `finish` showed that `MatchRoutineObject` in [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas) unconditionally rejected both `FlagSerialOnly` and `FlagNoTailCalls`. Every routine with a cross-routine tail call missed `Prebuilt` lowering, forcing `SectionBody` decoding and SSA lowering before `ObjectLink` reused the cached object anyway (`660` concrete + `659` generic misses in `fpas.fpasproj`; `1,530` generic + `71` concrete misses in `apps/gui-gallery`).

Changes:

- Added `HasParallel` on `Model.UnitSemantics` ([model.fpas](../../../src/fpas/compiler/compiler/semantic/model.fpas)) and cached it in the interface summary ([summary.fpas](../../../src/fpas/compiler/compiler/semantic/driver/cache/summary.fpas), `PayloadVersion` `'18'` in [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas), populated in [stdunits.fpas](../../../src/fpas/compiler/compiler/analysis/stdunits.fpas)).
- Matched `FlagSerialOnly` in serial programs and `FlagNoTailCalls` in parallel programs inside `IndexBundle`, `MatchRoutineObject`, and `SaveMissingUnits` in [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas).
- Selected the mode-matching copy of duplicate generic routines (`g:`) inside `ObjectLink.IndexProgram` ([link.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas)) and propagated `FlagNoTailCalls` to `ParallelWork` in [reachability.fpas](../../../src/fpas/compiler/compiler/backend/reachability.fpas).
- Published `bin/fpas.exe` (SHA-256 `ace56d94f34eee2e19199cc6894b6539970e96f04e9dd12c29a0361874ad0a88`) with `verify.cmd quick` (`57/57` checked).

Measured with the published compiler in isolated `--cache-dir` directories (warm relinks with target executable removed to bypass the build receipt):

| Metric | Step 0 baseline | After Step 4d | After Step 6a | Change vs Step 4d | Change vs Step 0 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `apps/gui-gallery` cold to empty cache | `31,064 ms` | `18,691 ms` | **`17,586 ms`** | `-5.9%` | **`-43.4%`** |
| `apps/gui-gallery` warm (`--progress=off`) | `8,139 ms` | `5,369 ms` | **`3,718 – 3,784 ms`** | **`-30.8%`** | **`-54.3%`** |
| `apps/gui-gallery` warm `finish` (`jsonl`) | — | `3,156 ms` | **`1,891 ms`** (`10,355/10,407` reused) | **`-40.1%`** | — |
| `fpas.fpasproj` warm (`--progress=off`) | `8,989 ms` | `8,578 – 8,742 ms` | **`5,611 ms`** | **`-35.8%`** | **`-37.6%`** |
| `fpas.fpasproj` warm `finish` (`jsonl`) | — | `4,813 ms` | **`2,172 ms`** (`10,260/10,339` reused) | **`-54.9%`** | — |

Verified `FpUnit` (`3/3`), `Cache` (`38/38`), `ExecutesDeepMutualTailCalls` (`1/1`), `TaskFailureReportsTheCallAcrossTemporaryRoots` (`1/1`), `InstalledSdk` (`10/10`), and `Parallel` (`40/40`).

### Step 6b status (flat relocation arrays, single-pass `.fpunit` handoff, and targeted generic lookup)

- Replaced per-relocation heap-allocated `LinkEntry` records on `UnitObject.RoutineObject.Links` with a flat unboxed `array of int64` (`Site`, `Kind`, `Ref` triples) across [unitobject.fpas](../../../src/fpas/compiler/compiler/ssa/unitobject.fpas), [builder.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/builder.fpas), and [link.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas) without changing the wire format.
- Retained verified `SectionCode` slices in memory during `Analysis.CheckNativeTarget` ([fpunit.fpas](../../../src/fpas/compiler/compiler/workspace/fpunit.fpas), [analysis.fpas](../../../src/fpas/compiler/compiler/analysis.fpas), [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas), [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas)) so dev codegen skips a second disk read per local `.fpunit` while `fpas check` retains nothing.
- Narrowed fallback bundle loading in `LookupPrebuilt` ([objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas)) by skipping uncached iterator cursor helpers, checking the generic's declaring unit first, and skipping `AllStandardLoaded` when a `g:Std.*` specialization references a non-`Std.` type argument.
- Cached canonical generic routine keys per slot, fast-pathed routines without local helpers or outgoing calls, and resolved `g:array.createfilled` / `g:array.generate` through `ArrayFactories.Wrapper` in [prebuilt.fpas](../../../src/fpas/compiler/compiler/lowering/deferred/prebuilt.fpas).
- Published `bin/fpas.exe` (SHA-256 `92559c4db9ca5548452695eb380b3c09e6b3792e6d327d14bc9a08aee57aaa5e`) with `verify.cmd quick` (`57/57` checked).

Measured with the published compiler in isolated `--cache-dir` directories (warm relinks with target executable removed):

| Metric | Step 0 baseline | After Step 6a | After Step 6b | Change vs Step 6a | Change vs Step 0 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `apps/gui-gallery` cold to empty cache | `31,064 ms` | `17,586 ms` | **`17,884 ms`** | `+1.7%` | **`-42.4%`** |
| `apps/gui-gallery` warm (`--progress=off`) | `8,139 ms` | `3,718 – 3,784 ms` | **`3,518 – 3,562 ms`** | **`-5.4%`** | **`-56.8%`** |
| `apps/gui-gallery` warm `finish` (`jsonl`) | — | `1,891 ms` | **`1,203 ms`** (`10,355/10,407` reused) | **`-36.4%`** | — |
| `fpas.fpasproj` cold to empty cache | `42,842 ms` | — | **`29,821 ms`** | — | **`-30.4%`** |
| `fpas.fpasproj` warm (`--progress=off`) | `8,989 ms` | `5,611 ms` | **`5,247 – 5,273 ms`** | **`-6.5%`** | **`-41.6%`** |
| `fpas.fpasproj` warm `finish` (`jsonl`) | — | `2,172 ms` | **`1,750 ms`** (`10,258/10,337` reused) | **`-19.4%`** | — |

Verified `FpUnit` (`3/3`), `Cache` (`38/38`), `ExecutesDeepMutualTailCalls` (`1/1`), `InstalledSdk` (`10/10`), and `Parallel` (`40/40`).

### Step 6c status (frontend interface restore, symbol registry, and discovery cleanups)

- Replaced quadratic array concatenations (`Parts`, `Modes`, `Labels`) in `ReadShape`, pre-sized `ReadTable`, and factored out `UnitKeyPrefix` in [identities.fpas](../../../src/fpas/compiler/compiler/semantic/driver/cache/identities.fpas).
- Cached one key prefix per unit in `BuildRegistry` ([cache.fpas](../../../src/fpas/compiler/compiler/semantic/driver/cache.fpas)).
- Skipped empty `dict` and `ArrayList` allocations in `Symbols.Read` and `ReadSequence` ([symbols.fpas](../../../src/fpas/compiler/compiler/semantic/driver/cache/symbols.fpas)).
- Added integer-keyed `NominalPlain` and scalar fast paths in `Types.Intern` ([types.fpas](../../../src/fpas/compiler/compiler/semantic/types.fpas)).
- Replaced quadratic `State.Units := State.Units + [Item]` in [sources.fpas](../../../src/fpas/compiler/compiler/semantic/driver/sources.fpas) and `Slots := Slots + ...` in [declarations.fpas](../../../src/fpas/compiler/compiler/lowering/declarations.fpas) with `ArrayList.Buffer`.
- Published `bin/fpas.exe` (SHA-256 `c4c021f69ce2047e3c2521f482ea16bacc453d3d1f9bd8210775181977da3c85`) with `verify.cmd quick` (`57/57` checked in `29,703 ms`, down from `54,688 ms` Step 0 baseline, `-45.7%`).

Measured with the published compiler in isolated `--cache-dir` directories (warm relinks with target executable removed):

| Metric | Step 0 baseline | After Step 6b | After Step 6c | Change vs Step 6b | Change vs Step 0 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `apps/gui-gallery` cold to empty cache | `31,064 ms` | `17,884 ms` | **`17,288 ms`** | `-3.3%` | **`-44.3%`** |
| `apps/gui-gallery` warm (`--progress=off`) | `8,139 ms` | `3,518 – 3,562 ms` | **`3,440 ms`** | `-2.2%` | **`-57.7%`** |
| `apps/gui-gallery` warm `Reuse` (`jsonl`) | — | `562 ms` | **`469 ms`** | **`-16.5%`** | — |
| `fpas.fpasproj` cold to empty cache | `42,842 ms` | `29,821 ms` | **`30,035 ms`** | `+0.7%` | **`-29.9%`** |
| `fpas.fpasproj` warm (`--progress=off`) | `8,989 ms` | `5,247 – 5,273 ms` | **`5,091 – 5,098 ms`** | **`-3.0%`** | **`-43.4%`** |
| `fpas.fpasproj` warm `Reuse` (`jsonl`) | — | `828 ms` | **`734 ms`** | **`-11.4%`** | — |
| `fpas check fpas.workspace` (57 projects) | `54,688 ms` | — | **`29,703 ms`** | — | **`-45.7%`** |

Verified `FpUnit` (`3/3`), `Cache` (`38/38`), `ExecutesDeepMutualTailCalls` (`1/1`), `InstalledSdk` (`10/10`), and `Parallel` (`40/40`).

## Next architectural tracks

After Steps 3 through 6c, compare the remaining warm `--progress=jsonl` breakdown against the targets in [Build performance overhaul](README.md) (`< 2.0 s` warm, `< 8.0 s` cold):

| Sub-phase (`jsonl`, warm relink) | `apps/gui-gallery` (`3,699 ms`) | `fpas.fpasproj` (`5,348 ms`) |
| --- | ---: | ---: |
| `startup + read + gap` | `687 ms` | `1,125 ms` |
| `Reuse` (interface restore) | `469 ms` | `734 ms` |
| `lower_setup` (`Declarations.CompileDeclarations`) | `328 ms` | `657 ms` |
| `finish` (`Prebuilt` + `Specs` + `Deferred`) | `1,250 ms` | `1,734 ms` |
| `emit + link + pe_write` | `859 ms` | `984 ms` |

Local bottlenecks are exhausted.
Closing the remaining gap to `< 2.0 s` warm and `< 8.0 s` cold requires one or both architectural tracks:

1. **Compact compiler allocation (cold and warm):** Flatten hot compiler record tables (`Syntax.Pool` / `Nodes.Node` and `Ssa.Instruction`) into parallel unboxed scalar arrays, or add value-type records / arena allocation to cut managed allocations and the `16.5 percent` ARC share.
2. **Unit-level dev linking (warm only):** Skip per-routine `Prebuilt` string verification and `Declarations.CompileDeclarations` for unchanged `.fpunit` packages using direct `(UnitIndex, SlotIndex)` links and cached `SectionSpecs` layouts.

Linux x86-64 verification of the unified `.fpunit` and `std.fplib` flow remains open.

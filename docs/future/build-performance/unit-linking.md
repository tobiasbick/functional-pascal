# Unit-level development builds

This plan is Track A of [Build performance](README.md).
It applies the Turbo Pascal and Free Pascal unit model to development builds:
the compiler checks and lowers only changed units and links unchanged units from their cached machine code.

## Starting point

- Each local unit has one `.fpunit` package in the project cache. The standard library ships as `std/std.fplib`. See [Unit format](../../pascal/program-structure/build/unit-format.md).
- `SectionCode` holds relocatable machine code with symbolic links by canonical name. See [Unit objects](../../pascal/program-structure/build/unit-objects.md).
- `CodeStamp` keeps the cached code of importers valid after a private body edit in a unit without generic exports.
- Lowering still runs for all units. For each reachable routine, `Prebuilt.TrySkipConcrete` or `Prebuilt.TrySkipGeneric` in [prebuilt.fpas](../../../src/fpas/compiler/compiler/lowering/deferred/prebuilt.fpas) verifies the cached object with string keys before it skips SSA lowering.

## Target build flow

1. Read the `.fpunit` headers. Find the dirty units: a unit is dirty if its `BodyDigest` or an imported `InterfaceDigest` changed, or if its package is missing.
2. Check the dirty units. Restore only the interfaces that they import.
3. Lower the dirty units and `$program`. Get the declarations of clean imports from their cached interfaces, not from `Declarations.CompileDeclarations`.
4. Link from the entry routine. Use cached code for clean units and new code for dirty units.

Estimated W1 time: header read and discovery `0.4 s` to `0.7 s`, check and lower of one unit `0.1 s` to `0.3 s`, link `0.5 s` to `0.9 s`.

## Step A0: Edit-loop benchmark

Status: **done** (Windows x86-64 baselines recorded in [Measured state](README.md#measured-state)).

The FPAS benchmark lives under `tools/edit-loop-bench/`:

- [edit-loop-bench.fpasproj](../../../tools/edit-loop-bench/edit-loop-bench.fpasproj)
- [main.fpas](../../../tools/edit-loop-bench/main.fpas)
- [workspace.fpas](../../../tools/edit-loop-bench/editloop/workspace.fpas)
- [jsonl.fpas](../../../tools/edit-loop-bench/editloop/jsonl.fpas)

Scripted edits applied to isolated copies under `.temp-data/edit-loop-bench/`:

| Target | W1 (private body, low fan-in) | W2 (private body, high fan-in) | W3 (exported signature, low fan-in) |
| --- | --- | --- | --- |
| `gui-gallery` | `src/pages/buttons/view.fpas` (1 importer) | `src/shared/sections.fpas` (24 importers) | `src/pages/buttons/view.fpas` (1 importer) |
| `fpas` | `compiler/cli/commands/initproject.fpas` (2 importers) | `compiler/source/diagnostics.fpas` (109 importers) | `compiler/cli/commands/initproject.fpas` (2 importers) |

Build and run from the repository root:

```sh
bin/fpas build tools/edit-loop-bench/edit-loop-bench.fpasproj .temp-data/edit-loop-bench.exe
.temp-data/edit-loop-bench.exe --runs 3
```

The benchmark defaults to `--runs 3` and prints the median wall time with `min..max` spread.
For `--progress=jsonl` runs, it redirects `stderr` to a file with `Std.Process.Child.StartWithOutputs` so pipe capture does not distort backend timing.
Note that `gui-gallery` W2 (`src/shared/sections.fpas`) exports generic functions, so importers re-validate its instantiations.
In contrast, `fpas` W2 (`compiler/source/diagnostics.fpas`) is non-generic with 109 importers and should trigger no cascade after Step A1.
Each scenario removes the output executable before timed runs and writes a fresh nonce on each edit.
The benchmark restores original bytes and runs one unmeasured warm build between W1, W2, and W3.
`Flow+save` separates the span between the last `check`/`reuse` event and the first `lower` event.

## Step A1: Stop invalidation cascades

Status: **done on Windows x86-64** (Linux x86-64 verification pending).

Measured post-A1 improvements on Windows x86-64 (`--runs 3`, file-redirected JSONL):

- `gui-gallery` W1 `Flow+save`: `4,531 ms` -> `141 ms` (-96.9%); median wall `10,887 ms` -> `4,898 ms`.
- `fpas` W1 `Flow+save`: `28,485 ms` (pre-A1 run under load; `4,156 ms` in A0) -> `234 ms`; median wall `7,060 ms`.
- `fpas` W2 `Flow+save` (109 importers): `8,094 ms` -> `313 ms` (-96.1%); median wall `13,596 ms` -> `7,478 ms`.
- `fpas` W3 `Flow+save`: `5,157 ms` -> `281 ms` (-94.6%); median wall `13,710 ms` -> `7,450 ms`.

Implement the [semantic boundary](unit-boundary.md):

1. Compute `InterfaceDigest` from exported declarations, exported type layouts, exported flow facts, exported generic bodies, and imported `InterfaceDigest` values.
2. Compute `BodyDigest` from the source bytes and the compiler and target identity.
3. Bind the flow summary of a unit to its `BodyDigest` and the `InterfaceDigest` of each import, not to the transitive `ValidationStamp`.
4. In `CheckUnits`, validate only the dirty units. Do not load the bodies of clean units after a body-only edit.

Done when:

- W1 and W2 do not load bodies of clean units.
- A body edit that adds host I/O to an exported routine still reports `ContractIo` and `parallel` diagnostics in importers.
- The `UnitCache` and `Cache` test suites pass, with new tests for both cases.

## Step A2: Link manifest

Status: **done on Windows x86-64** (Linux x86-64 verification pending).

The linker resolves types, globals, and C imports against the lowered program.
Without lowering, it must get this data from the packages.

Implemented in format version `FPAS OBJ 6` / `FPAS STD 6`:

1. Added a link manifest (`LinkManifest`) to `UnitObject.Bundle` (`SectionCode`) with:
   - type descriptors by canonical type key, including layouts, release routine names, generic origins, and C aggregates
   - globals by canonical key, with type key, mutability, initializer routine name, and ownership flag
   - C imports and C libraries by canonical key
   - routine header metadata (`UnitName`, `Captures`, `SignatureKey`, optional generic origin) on each `RoutineObject`
2. Bumped unit object and archive format headers to `FPAS OBJ 6` and `FPAS STD 6`.
3. Added `Compiler.Backend.X64.Object.Manifest` (`Materialize` and `VerifyCoverage`) and wired `Materialize` into `Executable.Prepare` for dev builds with loaded bundles.

Verified on Windows x86-64:

- `verify.cmd quick` rebuilt the compiler and `bin/std/std.fplib` (`28,541,327` -> `30,342,430` bytes, `+1.80 MB` / `+6.3%`) and checked 60/60 `fpas.workspace` projects in `35,188 ms`.
- Tests passed: `UnitObjectManifest` (2/2), `FpUnit` (3/3), `UnitCache` (22/22, including `WritesVersion6LinkManifestAndReusesCachedObjects`), `Toolchain.Cache` (6/6), and standalone `resources.fpas`, `recursive_types.fpas`, `globals.fpas`, and `generics.fpas`.
- `edit-loop-bench.exe --runs 3` post-A2 (pre-A3 full lowering still runs):
  - `gui-gallery` W0: median wall `4,434 ms` (`4098..4943`), JSONL `4,360 ms` (vs `4,391 ms` post-A1).
  - `fpas` W0 (531 units): median wall `6,974 ms` (`5875..7601`), JSONL `5,984 ms` (vs `5,391 ms` post-A1; transitional `+203 ms` `Lower` decode and `+297 ms` `Backend` `Materialize` overhead until Steps A3 and A5 skip clean-unit lowering and unify bundle indexing).

Done when: a W0 build of both target projects links from manifests and the executables pass the native test suites.

## Step A3: Skip lowering of clean units

Status: **Step A3-a done on Windows x86-64** (bundle-first cutoff and lazy manifest strings; Linux x86-64 verification pending). Step A3-b (skip `Declarations.CompileDeclarations` for clean units) remains.

Step A3-a implemented:

- Added `DirectManifest` fast path and `UseReject` fallback hook in [prebuilt.fpas](../../../src/fpas/compiler/compiler/lowering/deferred/prebuilt.fpas) and [lower.fpas](../../../src/fpas/compiler/compiler/lowering/lower.fpas).
- Added transactional bundle-closure verification (`ResolveBundleClosure`) in [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas) with public `Link*` constants in [link.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas).
- Made `SeedStrings` lazy in [manifest.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/manifest.fpas) and preserved `Archive.Selected.Texts` as the trailing slice of `Prog.Strings`.
- Added `SkipsCleanChainLoweringViaBundleManifestAndRelinksDirtyLeaf` in [unitcache.fpas](../../../tests/fpas/compiler/conformance/build/unitcache.fpas).

Verified on Windows x86-64 (`verify.cmd quick` 60/60 in `37,328 ms`, `UnitObjectManifest` 2/2, `FpUnit` 3/3, `UnitCache` 23/23, `Generics` 50/50, `Toolchain.Cache` 6/6, cached standalone `globals.fpas`, `resources.fpas`, `recursive_types.fpas`, `generics.fpas`).

`edit-loop-bench.exe --runs 3` post-A3a vs post-A2:

- `gui-gallery` W0: median wall `4,434 ms` -> `4,050 ms` (`3,779..4,052`), `Finish` `1,562` -> `594 ms` (-62.0%), `Lower` `407` -> `1,375 ms`.
- `gui-gallery` W1: median wall `6,094 ms` -> `4,654 ms` (`4,034..5,525`), `Finish` `2,922` -> `703 ms` (-75.9%), `Lower` `437` -> `1,047 ms`.
- `fpas` W0 (531 units): median wall `6,974 ms` -> `6,276 ms` (`5,727..10,230`), `Finish` `1,922` -> `812 ms` (-57.8%), `Lower` `781` -> `1,531 ms`.
- `fpas` W1 (531 units): median wall `7,544 ms` -> `6,333 ms` (`6,102..8,055`), `Finish` `3,594` -> `1,297 ms` (-63.9%), `Lower` `734` -> `2,094 ms`.
- `fpas` W2 (531 units): median wall `9,493 ms` -> `7,347 ms` (`6,176..7,484`), `Finish` `4,047` -> `1,735 ms` (-57.1%), `Lower` `797` -> `2,484 ms`.
- `fpas` W3 (531 units): median wall `8,848 ms` -> `6,887 ms` (`6,423..6,938`), `Finish` `4,578` -> `1,469 ms` (-67.9%), `Lower` `1,422` -> `2,375 ms`.

Remaining work (Step A3-b):

1. Lower only dirty units and `$program`.
2. Import declarations of clean units on demand from the semantic interface: routine signatures, record layouts, enum variants, and globals.
3. Start reachability at the entry routine. Follow symbolic links across cached bundles and new routines.
4. Keep the full lowering path for `--release`, `--debug`, and programs with application runtime entries.

Done when: W0 runs no lowering, and W1 lowers only the edited unit and `$program`.

## Step A4: Generic specializations

1. For a specialization that a dirty unit needs, look for an object with the same canonical key in the loaded packages. Lower it only if no package has it.
2. Store specialized record layouts and field default routine names in `SectionSpecs`. `Specs.CompileAll` must not run `CompileRecord` for a cached layout.
3. Store new specializations in the package of the dirty unit that requests them.

Done when: a page edit in `gui-gallery` lowers only specializations that no package contains.

## Step A5: Index-based link tables

Status: **implemented on Windows x86-64** (`Backend` target `< 0.5 s` not yet met; Linux x86-64 verification pending).

Implemented:

1. Returned `PreparedIndex` from `ObjectManifest.MaterializeWithIndex` in [manifest.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/manifest.fpas) so `Executable.Prepare` ([executable.fpas](../../../src/fpas/compiler/compiler/backend/executable.fpas)) installs precomputed program and slot tables directly via `ObjectLink.InstallIndex`.
2. Replaced per-relocation dictionary lookups in [link.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas) with `SlotBundle`/`SlotRoutine` arrays and lazily resolved per-bundle `ResolvedBundle` arrays (`Names`, `TypeIds`, `Globals`, `CImports`, `CLibraries`, `StringOffsets`).
3. Skipped redundant `SignatureKeyCached` string construction in `CanEmit` for `Prebuilt` routines and skipped duplicate `IndexProgram` scanning after `InstallIndex`.
4. Added `InstallsPreparedIndexForIndexBasedLinkLookups` in [unitobjectmanifest.fpas](../../../tests/fpas/compiler/unit/unitobjectmanifest.fpas).

Verified on Windows x86-64 (`verify.cmd quick` 60/60, `UnitObjectManifest` 3/3, `FpUnit` 3/3, `UnitCache` 24/24, `Generics` 50/50, `Toolchain.Cache` 6/6, cached standalone `globals.fpas`, `resources.fpas`, `recursive_types.fpas`, `generics.fpas`).

`edit-loop-bench.exe --runs 3` post-A5 vs post-A3a:

- `gui-gallery` W0: median wall `4,050` -> `3,776 ms` (`3,584..4,263`), `Backend` `1,093` -> `922 ms` (-15.6%).
- `gui-gallery` W1: median wall `4,654` -> `3,803 ms` (`3,743..4,313`, -18.3%), `Backend` `1,235` -> `922 ms` (-25.3%).
- `gui-gallery` W2: median wall `17,189` -> `16,420 ms`, `Backend` `1,422` -> `984 ms` (-30.8%).
- `fpas` W0 (531 units): median wall `6,276` -> `6,520 ms` (`5,296..8,557`; JSONL `5,875 ms`), `Backend` `1,344` -> `1,078 ms` (-19.8%).
- `fpas` W1 (531 units): median wall `6,333` -> `5,891 ms` (`5,806..7,068`, -7.0%), `Backend` `1,484` -> `1,078 ms` (-27.4%).
- `fpas` W2 (531 units): median wall `7,347` -> `5,991 ms` (`5,762..6,496`, -18.5%), `Backend` `1,953` -> `1,032 ms` (-47.2%).
- `fpas` W3 (531 units): median wall `6,887` -> `6,083 ms` (`6,008..11,668`, -11.7%), `Backend` `1,453` -> `1,125 ms` (-22.6%).

Done when: backend setup and routine emission together take less than `0.5 s` in W0 for both target projects.
Remaining gap: `~0.9..1.1 s` in `Backend` includes `MaterializeWithIndex`, emitting ~10,400–10,800 routines, fixup application, and PE writing.

## Step A6: Clean up and verify

1. Remove `Prebuilt.TrySkipConcrete` and `Prebuilt.TrySkipGeneric` if no build path uses them.
2. Update the handbook pages for caches, unit objects, and the unit format.
3. Verify all scenarios on x86-64 Linux.

## Risks

- **Parallel mode:** A package compiled for a serial program can contain tail calls that a parallel program cannot use. The linker must select a compatible object or lower the unit again.
- **Generic exports:** An edit in an exported generic body changes the code of each importer that instantiates it. `InterfaceDigest` must include these bodies.
- **Diagnostics:** Skipped checks must not hide errors. Every rule that crosses a unit boundary must depend on data in `InterfaceDigest`.

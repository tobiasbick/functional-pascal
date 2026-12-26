# Unit-level development builds

This plan is Track A of [Build performance](README.md).
It applies the Turbo Pascal and Free Pascal unit model to development builds:
the compiler checks and lowers only changed units and links unchanged units from their cached machine code.

## Current build flow

1. Read the `.fpunit` headers and interfaces. Check only dirty units: a unit is dirty if its `BodyDigest` or an imported `InterfaceDigest` changed. See the [semantic boundary](unit-boundary.md).
2. Lower `$program`, dirty units, and units with non-literal global initializers. Lower other clean units on demand when a lowered declaration refers to them.
3. Skip SSA lowering of each reachable routine that has a verified cached object. Get types, globals, and C imports from the link manifests.
4. Link from the entry routine with cached code for clean routines and new code for dirty routines.

The format version is `FPAS OBJ 7` / `FPAS STD 7`. See [Unit format](../../pascal/program-structure/build/unit-format.md) and [Unit objects](../../pascal/program-structure/build/unit-objects.md).

## Completed steps

All steps below are done on Windows x86-64. Linux x86-64 verification is in Step A7.
The Git history holds the implementation details and the measurements of each step.

| Step | Result | Main effect |
| --- | --- | --- |
| A0 | Edit-loop benchmark | Reproducible W0 to W3 and C0 measurements |
| A1 | `InterfaceDigest`, `FlowStamp`, cached export flow facts | `Flow+save` on body edits `4.5 s` to `0.1 s` (`gui-gallery` W1) |
| A2 | Link manifest in each unit object | The linker no longer needs lowered declarations of clean units |
| A3-a | Bundle-first prebuilt cutoff, lazy manifest strings | `Finish` 58 to 76 percent faster |
| A5 | Prepared manifest index, index-based link tables | `Backend` 16 to 47 percent faster |
| A5-b | Framed manifests, trusted decoding, no field-borrow copies | W0 24 to 30 percent faster |
| A3-b | Lazy unit lowering, deferred globals, retained code sections | `Lower` under `160 ms` in all warm scenarios |

## Step A0: Edit-loop benchmark

The benchmark lives in [edit-loop-bench.fpasproj](../../../tools/edit-loop-bench/edit-loop-bench.fpasproj).
[main.fpas](../../../tools/edit-loop-bench/main.fpas) runs the scenarios, [workspace.fpas](../../../tools/edit-loop-bench/editloop/workspace.fpas) applies the edits, and [jsonl.fpas](../../../tools/edit-loop-bench/editloop/jsonl.fpas) reads the phase events.

| Target | W1 (private body, low fan-in) | W2 (private body, high fan-in) | W3 (exported signature, low fan-in) |
| --- | --- | --- | --- |
| `gui-gallery` | `src/pages/buttons/view.fpas` (1 importer) | `src/shared/sections.fpas` (24 importers, generic exports) | `src/pages/buttons/view.fpas` (1 importer) |
| `fpas` | `compiler/cli/commands/initproject.fpas` (2 importers) | `compiler/source/diagnostics.fpas` (109 importers) | `compiler/cli/commands/initproject.fpas` (2 importers) |

Build and run from the repository root:

```sh
bin/fpas build tools/edit-loop-bench/edit-loop-bench.fpasproj .temp-data/edit-loop-bench.exe
.temp-data/edit-loop-bench.exe --runs 3
```

The benchmark edits isolated copies under `.temp-data/edit-loop-bench/`.
It removes the output executable before each timed run, writes a fresh nonce on each edit, and restores the original bytes after each scenario.
It redirects `stderr` of `--progress=jsonl` runs to a file, so pipe capture does not distort backend timing.

## Step A4: Generic specializations

Status: **implemented in source; re-measurement pending**.

Implemented changes:

1. **Split generic specializations into `SectionSpecs` (`Section 4`):**
   - [unitspecs.fpas](../../../src/fpas/compiler/compiler/ssa/unitspecs.fpas) encodes and decodes `FPASSPEC2` payloads with per-bundle `OwnerKey` fast-path tags and per-routine validity stamps.
   - [builder.fpas](../../../src/fpas/compiler/compiler/backend/x64/object/builder.fpas) splits concrete unit code (`SectionCode`) from generic specializations (`g:...` with type arguments) in `BuildManySplit`.
   - [objects.fpas](../../../src/fpas/compiler/compiler/output/cache/objects.fpas) loads valid `SectionSpecs` bundles on demand with an `OwnerKey` O(1) fast path and prehashed template/type-layout stamps.
2. **Separate generic body invalidation from concrete interfaces:**
   - [cache.fpas](../../../src/fpas/compiler/compiler/semantic/driver/cache.fpas) splits `GenericDigest` out of `ExportFlowDigest` so non-generic body edits do not cascade across importers of generic exports.
   - [instances.fpas](../../../src/fpas/compiler/compiler/semantic/rules/instances.fpas) skips clean generic instantiations, including memoized unchanged-owner local record and enum type arguments.
3. **Defer generic record members and persist startup-global purity:**
   - [declarations.fpas](../../../src/fpas/compiler/compiler/lowering/declarations.fpas) and [deferred.fpas](../../../src/fpas/compiler/compiler/lowering/deferred.fpas) defer generic record methods and field defaults to the reachability worklist, with an omitted-slot guard in [unitobject.fpas](../../../src/fpas/compiler/compiler/ssa/unitobject.fpas).
   - [checkcache.fpas](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas) persists `HasStartupGlobal` in `FlowSummary` (`PayloadVersion 21`) so warm builds do not re-scan stripped declaration trees.
4. **Tests:**
   - Verified before the final `FPASSPEC2` / `PayloadVersion 21` follow-up: `UnitObjectManifest` (4/4), `FpUnit` (4/4), `UnitCache` (29/29, including edited generic export and contract-IO propagation tests in [unitcache.fpas](../../../tests/fpas/compiler/conformance/build/unitcache.fpas)), `Generics` (50/50), `Reflection` (12/12), and `Tests.Native.Toolchain.Cache` (6/6).

Next action:

- Rebuild with `verify dev` and `fpas runtime std-lib bin/std/std.fplib` (about `25 s`), re-run the test suites, and run `edit-loop-bench --runs 3` to verify the targets below.

Done when:

- `gui-gallery` W2 and W3 take less than `4 s`.
- `fpas` W0 `Finish` takes less than `0.8 s`.
- A conformance test edits an exported generic body and gets new code in each importer (done).

## Step A6: Warm-build floor

Status: **planned**.

Without any lowering, `Startup+read`, `Check+reuse`, and `Backend` together take `2.2 s` (`gui-gallery` W0) and `3.0 s` (`fpas` W0).

| Phase | `gui-gallery` W0 | `fpas` W0 |
| --- | ---: | ---: |
| `Startup+read` | `641 ms` | `1,109 ms` |
| `Check+reuse` | `422 ms` | `672 ms` |
| `Backend` | `1,109 ms` | `1,235 ms` |

1. Profile one W0 build of each target with `fpas profile self --sample` and record the top routines of each phase.
2. `Startup+read`: measure the time for source discovery, file digests, and package reads. Find the units that the compiler reads more than one time.
3. `Check+reuse`: measure interface decoding and symbol restoration per unit. Decode only the interfaces that a dirty unit or `$program` imports.
4. `Backend`: measure manifest materialization, routine copy, fixups, and PE writing separately.
   Then decide between two options with data: reuse linked sections of unchanged units, or reduce the cost per reused routine.
5. Record the decision and the expected gain in this plan before implementation.

Done when: the three phases together take less than `1.2 s` in W0 for both targets.

## Step A7: Clean up and verify

1. Remove `Prebuilt.TrySkipConcrete` and `Prebuilt.TrySkipGeneric` if no build path uses them.
2. Update the handbook pages for caches, unit objects, and the unit format.
3. Run all scenarios on x86-64 Linux and record the results in [Build performance](README.md#measured-state).

## Risks

- **Parallel mode:** A package compiled for a serial program can contain tail calls that a parallel program cannot use. The linker must select a compatible object or lower the unit again.
- **Generic exports:** An edit in an exported generic body changes the code of each importer that instantiates it. `InterfaceDigest` must include these bodies.
- **Diagnostics:** Skipped checks must not hide errors. Every rule that crosses a unit boundary must depend on data in `InterfaceDigest`.
- **Lazy lowering:** A unit lowered on demand must not change the global initialization order. Conformance tests in [unitcache.fpas](../../../tests/fpas/compiler/conformance/build/unitcache.fpas) cover this case.

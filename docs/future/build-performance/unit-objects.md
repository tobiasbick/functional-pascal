# Phase 2. Expand unit-object reuse and skip lowering for cached routines

This phase raises relocatable unit-object reuse from 24–46 percent to at least 90 percent and stops the compiler from lowering and verifying SSA for routines that already have valid machine code.
See [Unit objects](../../pascal/program-structure/unit-objects.md) for the current format and flow.

## Root causes in the current pipeline

### Low eligibility in `Object.Builder`

[Compiler.Backend.X64.Object.Builder.Eligible](../../../src/fpas/compiler/compiler/backend/x64/object/builder.fpas#L140-L180) rejects a routine if its SSA graph contains any of these instructions or targets:

- `Op.GlobalGet`, `Op.GlobalSet`, `Op.GlobalPlace` (excludes every compiler unit that reads or writes module-level `var` state),
- `Op.HostCall` (excludes `Std.Io`, `Std.Process`, `Std.Time`, `Std.Net`, and most SDK wrappers),
- `Op.CallC`, `Op.CallCPointer`, `Op.CSymbol`, `Op.CLibraryHandle`, `Op.CCallback` (excludes every GUI widget and CUI wrapper),
- `Op.RunGraph`, `Op.RunBatch`, `Op.TaskCall`, `Op.GenerateParallel`,
- Any `Op.Call`, `Op.MakeClosure`, or `Op.RuntimeCallback` whose target fails `UniqueTarget()`.

`UniqueTarget()` rejects every routine whose `ObjectUnit` is empty.
Because generic specializations (`ArrayList.Append<T>`, `Maps.TryGet<K,V>`) and closures leave `ObjectUnit` empty, **every caller of a generic routine or closure is also disqualified**.
In `apps/gui-gallery`, this leaves 75.7 percent of non-runtime routines uncached. In `fpas.fpasproj`, 54.0 percent remain uncached.

### Wasted lowering and SSA verification

In [Compiler.Output.Native.CompileProgram](../../../src/fpas/compiler/compiler/output/native.fpas#L69-L103):

1. `Lower.Program` lowers every reachable routine from AST to SSA (`4.64 s` in `fpas.fpasproj`, `8.36 s` in `gui-gallery`).
2. `SaveDevObjects` loads `.fpobj` and `.fpstd` only *after* lowering finishes.
3. `ModuleVerify.Check` verifies the SSA graph of every routine, including routines that are already cached.
4. [Generate.Prepare](../../../src/fpas/compiler/compiler/backend/x64/generate.fpas#L387-L390) calls `ObjectLink.CanEmit` and overwrites the SSA graph with an empty `Ssa.Graph()`.

## Changes

### 2.1 Add symbolic relocations to `UnitObject`

Bump the wire magic in [Compiler.Ssa.UnitObject](../../../src/fpas/compiler/compiler/ssa/unitobject.fpas) (`FPAS OBJ 4` / `FPAS STD 4`) and add relocation tables and link kinds:

| Missing operation | New relocation table / kind | Resolution at link time |
| --- | --- | --- |
| `Op.GlobalGet`, `Op.GlobalSet`, `Op.GlobalPlace` | `GlobalNames` table + `TargetGlobalSlot` / `TargetGlobalFlag` | Resolve canonical qualified global name (`Unit.Binding`) to the active program's global slot offset and initializer flag. |
| `Op.HostCall` | `HostOps` table + `TargetHostOp` | Resolve canonical host operation name or ID (`fs.read`, `clock.now`) to the active program's host import adapter or runtime entry slot. |
| `Op.CallC`, `Op.CSymbol`, `Op.CLibraryHandle`, `Op.CCallback` | `CImports` table (libraries, symbol name, signature key) + `TargetCImport` / `TargetCLibrary` | Resolve against the active program's `Prog.CImports` and `Prog.CLibraries` entries, checking signature key equality. |
| Generic specializations and closures | Canonical routine symbol names | Assign deterministic names (`Unit.Routine<TypeKey,...>`, `Unit.Owner#closureN`) and record `ObjectUnit` on generic specializations and local closures. |

Verify in `ObjectLink.CanEmit` that every referenced global, host import, C import, and specialized routine exists in the active program with a matching type or signature key.
Keep `Op.RunGraph` and `Op.GenerateParallel` falling back to normal codegen until graph descriptors carry canonical keys.

### 2.2 Record per-routine dependency manifests in unit objects

Store the outgoing symbolic references (called routines, referenced globals, C imports, host imports, and string/type keys) in each `RoutineObject` header (already mostly present in `RoutineObject.Links`).
Add a small summary per routine:
- Referenced global names (so global initializers remain reachable),
- Referenced routine names (so reachability can traverse cached routines without their SSA graphs),
- Required C imports and host imports (so loader tables and runtime adapters stay complete).

### 2.3 Skip AST-to-SSA lowering for cached routines

Move unit-object lookup *before* `Lower.Program` in [Compiler.Output.Native](../../../src/fpas/compiler/compiler/output/native.fpas#L77-L101):

1. After `PrepareDevObjects` computes each unit's validation stamp, open matching `.fpobj` files and the indexed `<target>.fpstd` table of contents before lowering starts.
2. When [Deferred.Enqueue](../../../src/fpas/compiler/compiler/lowering/deferred.fpas#L139-L148) schedules a routine in development mode (`not Optimize and not DebugInfo`), check whether its declaring unit has a valid cached `RoutineObject` with a matching signature key.
3. If cached:
   - Leave the routine's `Ssa.Graph` empty and mark `Routine.Prebuilt := true`.
   - Enqueue its outgoing called routines, global initializers, C imports, and type descriptors directly from the `RoutineObject` link metadata instead of walking the AST.
4. In [ModuleVerify.CheckRoutine](../../../src/fpas/compiler/compiler/ssa/moduleverify.fpas#L263-L355), accept an empty graph when `Routine.Prebuilt` is true, matching the existing `Routine.RuntimeDefault` rule.
5. In `SaveDevObjects`, build and persist `.fpobj` bundles only for units that had no valid cached bundle.
6. In [Generate.Prepare](../../../src/fpas/compiler/compiler/backend/x64/generate.fpas#L387-L390), require `ObjectLink.CanEmit` for every `Routine.Prebuilt` routine; fall back to lowering only if an unexpected relocation mismatch occurs (or guard against mismatches before setting `Prebuilt`).

### 2.4 Handle generic specializations cleanly

Choose one strategy for generic routines (such as `Std.Collections.ArrayList` and `Std.Collections.LinkedHashMap`):
- **Option A (per-unit cache):** Emit generic specializations instantiated by unit `U` into `U`'s `.fpobj` bundle under canonical names `DeclUnit.Routine<TypeKey,...>`, and deduplicate by canonical name in `ObjectLink.IndexProgram`.
- **Option B (shared specialization cache):** Store generic specializations in a dedicated cache bucket keyed by `DeclUnitStamp + CanonicalName + ToolDigest`, shared across projects.

Option A requires less cache management and works immediately with `.fpstd` for standard-library internal instantiations.
Option B avoids recompiling `ArrayList.Append<int64>` separately for each user unit.

## Completion check

1. Run the [warm dev measurements](measurements.md#measurement-commands) on `fpas.fpasproj` and `apps/gui-gallery`.
2. Verify that non-runtime routine reuse rises from 46 percent to at least 90 percent on `fpas.fpasproj` and from 24 percent to at least 90 percent on `apps/gui-gallery`.
3. Verify that `loweringSsa` (`lower` + `finish`) on a warm build drops from 4.6–8.4 seconds to under 1.0 second.
4. Run `bin/fpas test fpas.workspace` including GUI, FFI, global initialization, runtime override, and ARC stress tests to confirm identical runtime behavior.

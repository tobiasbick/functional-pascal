# Semantic boundary for `.fpunit`

This document describes the remaining invalidation and metadata proposal for [Unified unit package plan](unit-package-plan.md).
See [Binary format for `.fpunit` and `.fplib`](../../pascal/program-structure/build/unit-format.md) for the implemented container layout.
Every rule maps directly to the compiler code inspected in FPAS.

## Coupling points

`CodeStamp` and `HasParallel` are already implemented; full two-hash invalidation and unit-level `(UnitIndex, SlotIndex)` trust remain open.

| Mechanism | Source | Cross-unit coupling |
| --- | --- | --- |
| `ValidationStamp` | [cache.fpas](../../../src/fpas/compiler/compiler/semantic/driver/cache.fpas) | Hashes raw `SourceDigest` and every imported unit's `ValidationStamp`. Any private body edit invalidates all downstream units. |
| `ReturnFacts` | [returns.fpas](../../../src/fpas/compiler/compiler/semantic/flow/returns.fpas), [summary.fpas](../../../src/fpas/compiler/compiler/semantic/driver/cache/summary.fpas) | Stores one slot index per routine that may return (`MayReturn`), scoped to the declaring unit. |
| `HostEffects` and `ContractCalls` | [effects.fpas](../../../src/fpas/compiler/compiler/semantic/flow/effects.fpas), [propagation.fpas](../../../src/fpas/compiler/compiler/semantic/flow/effects/propagation.fpas) | Tracks host I/O and contract calls for `parallel` restrictions, worker-math rules, and `ContractIo` diagnostics. |
| `requires` and `ensures` | [routines.fpas](../../../src/fpas/compiler/compiler/lowering/declarations/routines.fpas) | Lowers checks inside the callee body. Callers do not need contract ASTs to emit calls. |
| Generic specializations | [specializations.fpas](../../../src/fpas/compiler/compiler/lowering/specializations.fpas) | `CompileRecord` always runs with no prebuilt skip. `Prebuilt.TrySkipGeneric` checks canonical string keys for each routine specialization. |
| Concrete prebuilt matching | [deferred.fpas](../../../src/fpas/compiler/compiler/lowering/deferred.fpas) | `Deferred.Drain` calls `Prebuilt.TrySkipConcrete` and verifies outgoing string keys for each reachable routine. |

## Design decisions

### 1. Split the fingerprint into `InterfaceDigest` and `BodyDigest`

Replace the single transitive `ValidationStamp` in development builds with two hashes per unit:

| Hash | Inputs | Invalidates |
| --- | --- | --- |
| `InterfaceDigest` | Exported declarations, exported type layouts, exported `ReturnFacts`, exported effect flags, and imported `InterfaceDigest` values | Callers and dependent units |
| `BodyDigest` | Raw source file bytes and compiler/target identity | Only this unit's own code and body sections |

When a private body edit leaves exported declarations, `ReturnFacts`, and exported effect flags unchanged:

- Only the edited unit rebuilds its `.fpunit`.
- Downstream units remain valid without re-checking or re-lowering.

When a private body edit flips an exported fact (for example, adding host I/O to a routine or changing `MayReturn`):

- `InterfaceDigest` changes automatically.
- Downstream units that depend on that interface re-check and preserve `ContractIo`, `parallel`, and return diagnostics.

### 2. Freeze exported flow facts in the unit interface

Store compact, per-routine summary flags in the `.fpunit` interface section:

- `MayReturn` (1 bit per routine; replaces scanning all symbols for `ReturnFacts`).
- `HostEffect` restriction code (for `parallel` and worker-math diagnostics).
- `ContractCall` eligibility (whether calling the routine inside a contract is valid).

This keeps whole-program effect soundness without requiring every caller body to stay coupled to private source bytes.

### 3. Keep contracts local and generic templates lazy

- **Concrete `requires` and `ensures`:** Remain compiled inside the callee machine code. Exclude contract ASTs from the eager interface section (keep them only in the on-demand template/body section for diagnostics or queries).
- **Generic declarations (records and routines):** Store compact template ASTs and captured metadata in the on-demand template section of the declaring unit's `.fpunit`.
- **Generic specializations:** Cache both generic routine objects **and** generic record layouts/field defaults under canonical specialization keys, so `Specs.CompileAll` skips already-built record layouts and routine bodies instead of running `CompileRecord` and `TrySkipGeneric` on every warm build.

### 4. Trust valid units as a whole in development builds

When a `.fpunit` matches the compiler digest, target, `BodyDigest` (for owned units), and imported `InterfaceDigest` values:

- Skip `Prebuilt.TrySkipConcrete` per-routine string-key verification.
- Skip `Prebuilt.TrySkipGeneric` per-routine string-key verification.
- Link routine sections and relocations by unit/slot index tables instead of global canonical string keys.

### 5. Keep `--release` outside the development unit format

Development builds use `.fpunit` and `.fplib` for fast incremental compilation and direct linking.
`--release` builds continue to perform whole-program optimization and inlining from source.
Adding an IR section to `.fpunit` for release builds remains deferred until dev builds meet the `< 2.0 s` warm target.

## Decision

**Exported flow facts are included in `InterfaceDigest`.**
This keeps `ContractIo`, `parallel`, worker-math, and return diagnostics sound while leaving local private body edits isolated.
`MayReturn`, `HostEffect`, and `ContractCall` already exist during unit checking, so hashing them adds negligible cost compared to a syntax-only CRC.

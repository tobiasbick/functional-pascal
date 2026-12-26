# Discovery, parsing, and semantic verification

This proposal covers the checked input to lowering.
Follow the [work order](README.md#work-order) when adding types and operations.

## Goal

Resolve and check each `.fpasm` unit in `compiler-workspace`, `compiler-syntax` and `compiler-semantic`.
`fpas check`, semantic lint and `fpas build` must agree on language diagnostics with a cold or warm cache.
Pass only checked routines to lowering. Report a broken invariant after checking as `FP9001`.

## Unit discovery

For `uses ByteScan.X64 as Scan;`, look for `bytescan/x64.fpas` and `bytescan/x64.fpasm`.
Reject a conflict before consulting a cached unit. File order must never select the implementation.

| Owner | Proposed change |
| --- | --- |
| [C11 unit resolver](../../../src/bootstrap/frontend/unit.c) | If the dependency exists only as `.fpasm`, report that it requires the self-hosted compiler. |
| [Workspace files](../../../src/fpas/compiler/compiler/workspace/files.fpas) and [unit index](../../../src/fpas/compiler/compiler/workspace/unitindex.fpas) | Index both extensions in `units` projects and the SDK `std/` tree. |
| [Semantic source resolver](../../../src/fpas/compiler/compiler/semantic/driver/sources.fpas) | Apply the same lookup and conflict rules in `LoosePath` and project discovery. |

## Module layout

Group the proposed units by responsibility.

| Unit | Responsibility |
| --- | --- |
| `Compiler.Syntax.Fpasm.Model` | Store immutable syntax tables for declarations, blocks, instructions and terminators with UTF-8 byte spans. |
| `Compiler.Syntax.Fpasm.Parser` | Process [target directives](../../../src/fpas/compiler/compiler/source/directives.fpas). Parse signatures and blocks. Recover at line and block boundaries. |
| `Compiler.Semantic.Fpasm.Signatures` | Register checked signatures in [`Model.UnitSemantics`](../../../src/fpas/compiler/compiler/semantic/model.fpas). |
| `Compiler.Semantic.Fpasm.Catalog` | Give each mnemonic its operand types, result type, access permissions, effects and required CPU features. |
| `Compiler.Semantic.Fpasm.Dominance` | Check reachability, single assignment and dominance. |
| `Compiler.Semantic.Fpasm.Verify` | Check operations, arguments, permissions, literals and return values. |
| `Compiler.Semantic.Fpasm.Calls` | Check call sites, propagate effects and enforce the borrow and contract rules. |

## Semantic checks

### Phase 1

1. Match the unit name to its path. Reject `uses` clauses, globals and type declarations.
2. Enforce the [boundary types](language.md#boundary-types). Reject `var` on scalar parameters.
3. Require `block entry:` first with no parameters. Reject duplicate names, unreachable blocks and missing or extra terminators.
4. Match each edge to the target block parameters. Check every return against the routine signature.
5. Reject duplicate register definitions, shadowed parameters and uses that the definition does not dominate.
6. Match each operand to the catalog. Reject implicit conversions and out-of-range literals.
7. Check the [span element type](language.md#spans) and the `uint64` index. Reject writes through read-only parameters.
8. Check [argument locations](language.md#aliasing) in evaluation order. Record the runtime checks for dynamic overlaps.
9. Resolve local calls and propagate [effects](#effects) before checking contracts in callers.

### Phase 2

Extend the scalar catalog with the [three byte vector operations](language.md#operation-catalog).
Allow checked `v16u8` loads and stores only on `array of uint8`.
Keep vectors inside the routine. Reject vector parameters and results in routine signatures.
The baseline defines `u32.tzcnt` for every input, including zero. It requires no optional CPU feature.

### Effects

Mark a routine that writes a span as impure.
Propagate effects through helper calls until the result is stable.
For a variant set, report the union of the effects of all its bodies.
Reject impure calls in [contracts](../../pascal/language/functions/contracts.md#restrictions-and-failures), including calls through helpers or callbacks.
Keep the same restrictions when the caller uses a cached interface.

### Later extensions

Reject unavailable types, annotations and operations during semantic checking.
Enable each group only with its implementation and tests.

| Extension | Checks to add |
| --- | --- |
| [Feature variants](language.md#feature-variants) | Require one baseline and identical signatures and visibility. Normalize feature sets. Reject unknown or duplicate features, duplicate sets and incomparable sets. |
| Specialized instructions | Check all required features against the body declaration. Resolve calls to the variant set. Forbid direct calls to a specialized body. |
| [Unchecked pointers](language.md#unchecked-pointers) | Track the source borrow, element type and permissions through derivations and block arguments. Reject escapes, permission changes and C pointer conversions. |
| [Atomics](language.md#atomic-memory) | Require a live shared cell of the correct width. Reject ordinary spans and pointers. Track ordering and alignment requirements separately from type checks. |

Mark unchecked accesses and atomic operations as impure.
Propagate unchecked access to the public declaration so callers can find it through `fpas doc`.

## Unit cache integration

Use the existing [unit package](../../pascal/program-structure/build/unit-format.md#validation-and-loading) checks.
Store checked signatures, parameter modes, effects and any variant requirements in the interface.
Keep body dependencies for native code and inlined callers.
Recheck dependent callers when a changed signature, access mode or effect invalidates their assumptions.
Reuse a valid interface without parsing the unchanged body.
CPU features of the machine that ran the checker must never determine the exported variant set.

## Tests

For each diagnostic, compare the code and location from `fpas check` and `fpas build`.
Repeat after filling the cache. Include a corrected case that builds and runs.

| Group | Cases |
| --- | --- |
| Discovery | Both extensions for one unit, a conflict added after caching and a bootstrap dependency on `.fpasm` |
| Scalars and blocks | Unsupported results, mismatched edge arguments, duplicate definitions, use before definition and an out-of-range literal |
| Borrows and effects | Write through a read-only span, overlap with `var` and a helper that gains a write after its caller was cached |
| SSE2 | A byte vector over the wrong element type, a vector return and a valid baseline byte search |
| Feature variants | Missing or duplicate baseline, incomparable sets, reordered feature names, mismatched signatures and a missing feature |
| Pointers | Export a borrowed address, write through a read-only pointer after a merge, or convert an address through a C pointer |
| Atomics | Use a `var` array in place of shared storage or request an unsupported cell width |

The [backend tests](backend.md#verification-tests) cover dynamic checks and native execution.

# Effect analysis and coverage

Phases 1 and 2 of the [plan](README.md) require no new syntax.
Use the shared [semantic driver](../../pascal/program-structure/build/compiler-source.md#semantic-model) for both `check` and `build`.
Keep phase 2 inference advisory until the user approves the language rules.

## Phase 1. Check effects

### Establish the contract behavior

The [contract rules](../../pascal/language/functions/contracts.md) require read-only clauses.
[Assignment checking](../../../src/fpas/compiler/compiler/semantic/statements/values.fpas) records writes to mutable globals.
[Effect propagation](../../../src/fpas/compiler/compiler/semantic/flow/effects/propagation.fpas) separates such writes from host I/O.
The direct contract check consults the host I/O set.
This source review identifies a possible gap. A reproducer must establish the actual behavior.

1. Declare a global counter and a predicate that increments it and returns true.
2. Call the predicate from `requires` and `ensures` in separate fixtures.
3. Repeat through a private helper, a second unit and a callback.
4. Check a predicate that reads the counter without writing it. Record this result separately.
5. Use a predicate that increments a local copy as the positive control.
6. If a global write passes, fix the shared check and retain the failing case as a regression test.

A global read can satisfy a read-only rule while violating purity.
Measure the impact of requiring pure contract expressions before adopting that stronger rule.
Allow a clause to inspect the value of a `var` parameter at the specified entry or return point.
Forbid calls that change caller storage during the clause.

### Collect facts once

Extend the [semantic model](../../../src/fpas/compiler/compiler/semantic/model.fpas) and [effect collection](../../../src/fpas/compiler/compiler/semantic/flow/effects.fpas).
Record the source location and resolved identity of each operation.
Keep distinct facts for the following decisions.

| Fact | Use |
| --- | --- |
| Host read, host write or nondeterministic input | Distinguish a permitted parallel read from a deterministic computation. |
| Mutable global read or write | Reject either effect in pure code. Detect a write through a borrowed field or index. |
| Writes through parameters | Record the affected parameter slots. Map each slot to its actual storage root at a call. |
| Escape or identity observation | Reject a reference that can expose or retain local storage. |
| Unknown target or missing summary | Withhold proof and retain the first unresolved edge. |
| Possible failure or divergence | Restrict transformations independently of purity. A return path alone cannot prove termination. |

Use the [call sites](../../../src/fpas/compiler/compiler/semantic/flow/effects/sites.fpas) and [generic dispatch](../../../src/fpas/compiler/compiler/semantic/flow/effects/implied.fpas) to include implicit work.
Cover field defaults, constraint methods, iteration, release procedures, contract expressions and indirect calls.
Inspect global initializers even when a binding is immutable.
Classify intrinsics by resolved identity and operation. Require an explicit rule for a new operation.
Do not infer purity from a unit name, a familiar method name or permission to run on a worker.

### Propagate the facts

1. Build the call graph from checked declarations and concrete substitutions.
2. Group mutually recursive routines. Combine effects until each group reaches a fixed point.
3. At each call, translate parameter writes to caller storage with the existing ownership and place information.
4. Discharge a local write only after proving isolation. Retain the effect for an alias, unknown root or escape.
5. Keep contracts, [parallel initializers](../../pascal/language/concurrency/parallel.md) and pure functions as separate consumers of the facts.
6. Report a shortest path from the rejected promise to the effect. Resolve ties by source order.

For a recursive group, a known back edge adds no external effect by itself.
An unknown edge must remain unknown. A single reachable clock read must disqualify the entire group.

## Phase 2. Measure coverage

Run the analysis over the production compiler and `src/fpas/std` for each supported target.
Use a temporary FPAS tool or the compiler test harness. Keep reports in `.temp-data/`.

1. Count declarations once per unit and target. Report generic instances separately.
2. Separate public functions, private helpers, methods, closures, external declarations and procedures.
3. Classify each function as proven pure, conditional on inputs such as a callback, observably effectful or unresolved.
4. Record the first reason and one call path for each rejected candidate. Separate type restrictions from body effects.
5. Count affected contracts and callers. Review the [pilot cases](adoption.md) by hand.
6. Compare clean checks, repeated checks and one-helper edits against the same source revision without the extra analysis.
7. Record compiler time, peak memory, cache size and invalidated units separately.

Publish counts with denominators and target details. Explain differences between Windows and Linux.
Do not estimate purity from the absence of `var` in a signature.
Proceed to syntax review with the coverage report, representative diagnostics and the smallest useful set of supported types.

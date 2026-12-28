# Pure functions and guaranteed referential transparency

See [pure functions](../../pascal/language/functions/pure.md) for the checked declarations, library APIs and scalar call optimization.
Conditional purity for generic collection operations and broader substitutions remain open.
The [language handbook](../../pascal/language/semantics.md) describes the general value and effect rules.
An ordinary function can write output or change a caller's value.

## Goal

Let a library promise that a call depends only on its input values.
Let the compiler reject a change that breaks this promise, even in a private helper in another unit.
Within the [specified value domain](semantics.md), callers can replace a successful pure call on values with its result.
For instance, replacing `Gcd(48, 18)` with `6` must preserve every permitted observation.

Keep ordinary functions, procedures, host operations and explicit mutation available.
Use one proposed modifier, `pure`. Keep the analysis of individual effects inside the compiler.
Exclude a general effect language, a second set of collection APIs and automatic memoization.

## Work order

| Phase | Deliverable | Completion check |
| --- | --- | --- |
| 1 | [Effects and contracts](analysis.md#phase-1-check-effects) | Trace a forbidden effect through private helpers and imported units. Resolve the suspected contract gap with a regression test. |
| 2 | [Inference and inventory](analysis.md#phase-2-measure-coverage) | Classify compiler and library routines without new syntax. Report unknown cases and the cost of analysis. |
| 3 | [Declarations and direct calls](language.md#phase-3-declarations) | Check the first value domain in both source and cached builds. Reject a broken promise at its declaration. |
| 4 | [Function types and generics](language.md#phase-4-function-values) | Preserve the guarantee through callbacks, captures, constraints and generic instances. |
| 5 | [Library and compiler adoption](adoption.md) | Verify selected APIs and contract predicates. Record blockers for the remaining candidates. |
| 6 | [Runtime observations](runtime.md#phase-6-prove-substitution) | Test substitution on both native targets. Publish the exact set of supported values and contexts. |
| 7 | [Optional optimization](runtime.md#phase-7-evaluate-optimizations) | Require a separate proof for each transformation. Retain only measured improvements. |

Use the [verification matrix](verification.md) in every phase. Start with the narrow rules in [Semantics](semantics.md).
Keep a type outside the guarantee until its observations pass the phase 6 checks.
Run those checks for the initial domain before exposing the first public guarantee.
Phase 7 is independent of language acceptance.

## Decision points

1. Review the coverage report before choosing the first public APIs.
2. Obtain explicit approval for the [proposed syntax](language.md) before changing either parser or the grammar.
3. Review any change to the set of valid contract expressions separately from the declaration syntax.
4. If a candidate needs observable identity, keep it outside the value domain and record the reason.

The [future work index](../README.md) lists related proposals.

# Runtime behavior and substitution

This page defines the evidence for the [value guarantee](semantics.md).
Phase 6 extends the checks that each earlier phase must apply to its own value domain.

## Phase 6. Prove substitution

For each admitted type, list all ways FPAS code can observe the value.
For each operation, show that replacing a call with its successful result preserves those observations.
Include surrounding ordinary code that receives the result.
Use the [native compiler](../../pascal/program-structure/compiler/native-compiler.md) and runtime to check the argument against the emitted code.
Tests can expose a counterexample. Passing a finite test set alone cannot prove the property.

### Storage and lifetime

[Weak references](../../pascal/std/memory.md) can reveal when a managed value loses its last strong reference.
Consider two independent calls that each construct an equal array.
Keep the first array alive. Create a weak reference to the second and drop its last strong reference.
If a transformation shares the two arrays, the weak reference can still reach the second result.

1. Extend the [weak reference fixture](../../../tests/native/runtime/weak_arc.fpas) with this case.
2. Repeat with a returned record that contains an array and with a captured value.
3. Compare independent allocation, copying, mutation of one copy and promotion of a weak reference.
4. Check for changes in release order and resource cleanup on success and failure.
5. Reject the general substitution guarantee for any type whose storage identity remains observable.

Prohibiting weak operations inside a pure body alone cannot protect observations made by its callers.
Keep such results outside unrestricted substitution. A local optimization can still prove that no observer exists at a particular use.
Any change to the public lifetime rules requires a separate design decision.

### Numeric observations

[FPAS comparisons](../../pascal/language/basics/operators.md#comparisons-in-and-is) treat the two signed zeroes as equal.
[SignBit](../../../src/fpas/std/math.fpas) can distinguish them.
Include observable sign bits, NaN representations, infinities, subnormal values and rounding in the comparison.
Check conversions, constant folding and runtime arithmetic against the same target rules.
If foreign code can change the floating-point environment, prove isolation or exclude the affected operations.

Audit each native math import for determinism and observable host state.
Permission to run an operation in a [parallel calculation](../../pascal/std/math.md#parallel-calculation) supplies no such proof.
Do not promise identical results across operating systems or math libraries without a separate specification.

### Intrinsics and external calls

Maintain a reviewed set of operations with exact identities, input restrictions and observable effects.
Start with checked built-in value operations. Exclude unknown C calls and raw addresses.
For a low-level kernel, check all reachable variants, reads, writes, aliases and bounds.
An input span must refer to stable data for the full call.
Exclude shared mutable storage, atomics and unchecked memory access.
If the compiler cannot establish these facts, reject the pure use.

## Phase 7. Evaluate optimizations

Keep the semantic proof independent of the optimizer.
Pass verified facts into lowering and SSA only after establishing the checks below.

| Transformation | Additional proof |
| --- | --- |
| Reuse an earlier result | The earlier call dominates this use and returned successfully. Inputs and captures match. Sharing cannot change identity or lifetime observations. |
| Remove an unused call | The call terminates successfully. Retain all required argument evaluations and checks. |
| Move a call out of a loop | Inputs are invariant. Preserve zero iterations, branch conditions, failure order and object lifetime. |
| Fold a constant call | Evaluation is bounded and agrees with target arithmetic, contracts and runtime diagnostics. Otherwise keep the call. |
| Evaluate calls in parallel | Preserve dependencies, observable failure order, cancellation and collection order. Defer if any proof is missing. |

Start with repeated integer calculations. Compare generated code and runtime against a build without the transformation.
Measure compiler time and memory separately. Report unchanged, improved and slower cases.
Reject a transformation if a [substitution test](verification.md#substitution-tests) changes behavior.
Keep the language feature available even if no optimization passes these checks.

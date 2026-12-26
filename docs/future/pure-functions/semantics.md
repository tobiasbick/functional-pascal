# Semantics of pure calls

This page defines the proposed guarantee for [pure functions](README.md).
The [existing value rules](../../pascal/language/semantics.md) supply the starting point.

## What callers can rely on

Fix the program, target, type arguments and permitted numeric environment.
Include the receiver and immutable captures in the inputs. Evaluate argument expressions in source order.
The promise starts with these values. An argument expression can itself read a clock or change state.

For the same inputs, a pure call must produce the same value or the same language-defined failure, or diverge consistently.
No evaluation can change state visible to another part of the program.
If the call returns a value, replacing that call on those inputs with the value must preserve every permitted observation.
This property is referential transparency within the specified domain.

Observable behavior includes returned values, subsequent control flow, output, writes, termination and the first runtime diagnostic.
Preserve the order of effects in the surrounding program.
Exclude elapsed time, profiler events and exhaustion of machine resources from the mathematical guarantee.
Preserve observable object lifetimes wherever FPAS exposes them. See [runtime checks](runtime.md).

## Initial value domain

| Input or result | Proposed treatment |
| --- | --- |
| Boolean, integer, character, fieldless enum | Admit built-in deterministic operations with their existing checks. |
| Subrange or distinct type | Check the base type, conversions and range checks. |
| Record, enum payload, `option` or `result` | Check all fields, payloads, defaults and implicit operations recursively. Start with values that expose no storage identity. |
| String, array or dictionary | Require a proof for storage lifetime and identity. Preserve dictionary iteration order. |
| Floating-point value | Require the numeric rules in [Runtime](runtime.md#numeric-observations). |
| Function value | Require the [callback rules](language.md#phase-4-function-values) and check each capture. |
| Owner, shared handle, pointer, weak reference or task | Exclude from the first domain, including nested fields and captures. |

Compare values by all permitted observations. Language equality alone can miss a difference.
For a recursive type, visit each concrete type once and check every path to a field that can expose state.
An unresolved type cannot establish a guarantee.

## Operations inside a pure function

- Allow branches, loops, recursion, local bindings and updates to independent local values.
- Allow a helper to change a local copy only if all writes stay inside the call and no alias escapes.
- Reject a `var` parameter on a declared pure function. Check the receiver by the same rule.
- Permit a global `const` only if its initializer and transitive dependencies produce a stable value from permitted inputs.
- Reject access to mutable globals, clocks, environment variables, files, console streams and system randomness.
- Reject raw memory access, synchronization, cancellation observations and operations that depend on task scheduling.
- Require proof for every intrinsic, implicit call and external operation. An unknown effect prevents certification.

A read can violate the promise without writing anything.
For example, `Time.Now()` can return a different instant on the next call.
A caller can read the instant once and pass it to a pure calendar calculation.

## Failures and evaluation

`None` and `Error` are values. Allow `try` in a pure function body when its operand passes the same checks.
Keep the [contract rules](../../pascal/language/functions/contracts.md) for early returns and clause ordering.
Check the preconditions and postconditions as part of the call.

Purity gives no termination guarantee. A checked overflow, a failed contract or `panic` can stop evaluation.
A failed or divergent call has no successful value to substitute.
Preserve the point of failure, its diagnostic and any earlier effects.
A compiler that cannot prove termination and success must preserve evaluation whenever removing it could change behavior.
Keep short-circuit evaluation and unused branches intact.

## Boundary of the guarantee

A pure function can receive the result of an effectful expression.
Replacing two calls to `Gcd` on identical integers is valid after those integers have been evaluated.
Merging two reads that compute the integers can remove an effect.
Keep the proof about the function separate from the proof about its complete call expression.

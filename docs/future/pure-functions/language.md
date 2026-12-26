# Declarations, function types and unit interfaces

Phases 3 and 4 of the [plan](README.md) propose syntax.
The [grammar](../../specs/grammar.ebnf) remains authoritative until the user approves a change.
Apply the [semantic rules](semantics.md) to every accepted declaration.

## Phase 3. Declarations

Use `pure function` for a named function or method.
Place `pure` immediately before `function`, after any visibility and static modifiers.
Keep `end function`. Use the same rule for nested named functions.
Exclude `pure procedure`, a second annotation spelling and unchecked purity assertions on imports.

### Check the promise

- Treat an explicit declaration as a public guarantee. Check its body even when no caller uses it.
- Infer facts for private helpers without requiring a modifier on each helper.
- Require an explicit guarantee for a public function that other units rely on as pure.
- Permit an ordinary function to call a pure function. Preserve ordinary effectful calls outside pure contexts.
- Reject a pure declaration with writable parameters, unsupported value types or a forbidden transitive effect.
- For a helper that writes through a parameter, use the [storage proof](analysis.md#propagate-the-facts) at each call site.
- Check every exit, implicit operation and contract. Keep unknown operations outside the guarantee.

A diagnostic must identify the declaration, offending operation and shortest available call path.
For a rejected callback, identify the parameter and actual target.
For a global read, identify the binding and its declaration.
Give a specific remedy when possible, such as passing a timestamp as a value.

### Integrate the toolchain

1. Audit identifiers that the proposed modifier could affect. Decide its lexical treatment before editing the grammar.
2. Update the [bootstrap parser](../../pascal/program-structure/build/bootstrap-source.md) and the [production parser](../../pascal/program-structure/build/compiler-source.md#syntax) together.
3. Preserve the modifier in syntax trees, declarations, signature displays and source queries.
4. Check the promise in the semantic driver before lowering. Pass only checked facts to later stages.
5. Update formatting, completion, refactoring, API lookup and diagnostic documentation.
6. Check a complete bootstrap from source before using the modifier in compiler or standard library declarations.

Keep runtime calling conventions unchanged unless a separate layout review establishes a need.
Report a broken compiler invariant as `FP9001`. Issue language diagnostics only in the parser or semantic checker.

## Phase 4. Function values

Use `pure function` in a function type to require a checked callback.
Follow the existing [closure rules](../../pascal/language/functions/closures.md) for captures and lifetimes.

| Use | Required behavior |
| --- | --- |
| Pure function passed to an ordinary parameter | Accept if the remaining signature matches. The receiving code has no purity promise for that parameter. |
| Ordinary function value passed to a pure parameter | Reject if the value carries no proof. A matching signature cannot supply one. |
| Anonymous function in a pure context | Check its body and every captured value against the expected type. |
| Nested function returned to a caller | Retain the guarantee only if the closure and its environment pass the lifetime checks. |
| Call through a generic constraint | Verify the requirement and the selected implementation after substitution. |
| Unknown indirect target | Require a checked function type or reject the proof. |

Include the modifier in type equality, assignment checks, nested signatures and canonical cache keys.
Check nested parameter positions in the correct direction. Start with exact matching for nested function types.
Keep renamed argument labels independent of effect identity.
An unrelated function with the same signature must never supply proof for the selected target.

### Generic collection operations

Evaluate conditional inference for `Map`, `Filter` and `Fold` before changing their public signatures.
Record which function parameters a routine invokes and what it does independently of them.
At a call, combine these facts with the supplied functions and concrete types.
Reject the pure use if any invoked callback lacks proof.
Keep ordinary effectful uses available with the same API.
Compare an explicit pure callback requirement with inference on the existing API.
Treat an inferred conditional summary as experimental until its public interface and invalidation rules receive approval.
Until then, require an explicit promise at each unit boundary.
If inference cannot express the dependency safely, keep that operation outside the first pure subset.

## Unit interfaces and caches

Extend [unit summaries](../../../src/fpas/compiler/compiler/semantic/driver/cache/summary.fpas) and the [unit cache](../../pascal/program-structure/build/compiler-source.md#unit-cache).
Store the declared promise, verified facts, conditional dependencies and relevant target configuration.
Distinguish a verified empty effect set from missing information.
Version the summaries and rebuild incompatible entries.

Fingerprint public promises and any inferred facts that cross a unit boundary.
Recheck a private body when it changes. Revalidate dependent proofs if its effects change.
Invalidate affected generic instances, indirect targets, standard library bundles and native artifacts.
If a changed body breaks an exported promise, reject the provider before reusing a dependent build.
Use the [cache matrix](verification.md#cache-transitions) to verify each transition.

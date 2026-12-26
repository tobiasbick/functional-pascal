# Verification matrix

Apply this matrix to each phase of the [plan](README.md).
Use the [compiler conformance harness](../../pascal/program-structure/build/compiler-tests.md) and native runtime fixtures.
Keep test programs in FPAS. Use separate fixtures for language diagnostics and runtime behavior.

## Language checks

For each rule, provide a valid program and a failing program that differ in one relevant operation.
Require the same diagnostic code, source span and cause from `check` and `build`.
Build and run the valid program. Repeat with cached units.

| Area | Accept | Reject in a pure context |
| --- | --- | --- |
| Local state | Update a local integer or an isolated record field. | Update a global, caller field or alias of shared state. |
| Initialization | Read a constant derived from integer literals. | Read a constant initialized from the environment. |
| Calls | Reach a checked private helper through two units. | Add a clock read in the deepest helper. |
| Recursion | Check mutually recursive predicates with a decreasing input. | Add a host write on one recursive branch. |
| Implicit work | Resolve a deterministic field default or iterator. | Hide a host read in a default, iterator, constraint method or cleanup routine. |
| Closures | Capture a supported immutable value. | Capture a shared handle or call a target without proof. |
| Function types | Supply a checked predicate to a pure parameter. | Assign an ordinary callback to a pure parameter through an alias or nested type. |
| Generics | Instantiate a checked function with supported values. | Substitute a type whose method reads mutable state. |
| Contracts | Read entry values and the successful result. | Reach a global write through a predicate. |
| Intrinsics | Resolve a known deterministic built-in. | Substitute a user method with the same name and a forbidden effect. |
| Host access | Pass a timestamp to a calendar calculation. | Read time, a file or a worker's cancellation state inside the call. |

Keep controls for ordinary functions and permitted parallel reads.
Verify that adding an unrelated callback with the same signature cannot change a proven direct call.
Check modifier placement, formatted output, source queries and diagnostics for unsupported declarations.

## Cache transitions

Use three units. Put the caller in the first and the public promise in the second.
In the third, export a pure function that calls a private helper.
Let the second unit call this export. Make the first unit require the second unit's guarantee.

1. Check with an empty cache. Build from the populated cache.
2. Repeat in the reverse order. Compare diagnostics and execution with a clean build.
3. Edit only the private helper body to introduce a forbidden effect. Keep its signature unchanged.
4. Require rejection in the third unit. Verify that the compiler cannot reuse a stale executable.
5. Restore the body. Require a successful check and build without manual cache cleanup.
6. Remove the second unit's public promise. Verify rejection in the first unit.
7. Repeat with a changed capture, a different generic instance and an updated standard library bundle.
8. Test missing, incompatible and corrupt summaries. Require fresh analysis before the compiler accepts a promise.

## Substitution tests

Compare two native programs under the same inputs.
In the first program, evaluate the original call. In the second, substitute its known successful result.
Retain argument evaluation and every surrounding effect.
Compare return values, output streams, exit status, visible state and the first diagnostic.

- Compare `Gcd(48, 18)` with `6`. Repeat with a counted argument expression and check the count.
- Compare a valid leap date and an invalid date. Preserve the exact error variant.
- Check signed zero with a sign observer and test the [weak reference case](runtime.md#storage-and-lifetime).
- Keep failed checks in an untaken branch. Verify that no failure moves before a preceding output operation.
- Retain the first of two distinct failures. Check overflow, division by zero, `panic` and a failed postcondition.
- Inspect control flow for a possibly divergent call. Use bounded execution to catch regressions without treating a timeout as a proof.

## Release evidence

Run development and release builds on native x86-64 Windows and Linux.
For WSL, use a checkout and build directory on the Linux filesystem.
Verify a clean bootstrap, the workspace, the published SDK and a consumer outside the checkout.
Record the revision, target, settings, cache state, proof coverage and unresolved cases.

After implementation, update the grammar, handbook, agent guides, CLI diagnostics and compiler source map.
Add runnable documentation tests only for accepted syntax.
Publish the supported value domain and the exclusions alongside the first public promise.

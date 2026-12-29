# Pure function gaps

See the [pure function rules](../pascal/language/functions/pure.md) for the guarantees that callers can use.
Remove each item when its checks pass.

## Generic callbacks across units

The [checker](../../src/fpas/compiler/compiler/semantic/flow/effects/conditional.fpas) can prove a [direct generic call](../pascal/language/functions/pure.md#generic-callbacks) with specific callbacks.
The inferred callback requirements in a unit interface are experimental.
Storing a callback in an ordinary function variable loses its guarantee.

- Decide which inferred requirements an importing unit can rely on after a provider changes.
- Use the [cache tests](../../tests/fpas/compiler/conformance/analysis/conditionalcache.fpas) to compare clean and cached results from `check` and `build`.
  Change a forwarded callback, a capture and a private helper separately.
  Require the same diagnostic in both commands and success after each repair.
- Reject [stale callback positions](../../tests/fpas/compiler/conformance/analysis/puresummary.fpas).
  Keep [ordinary calls with effectful callbacks](../../tests/fpas/compiler/conformance/language/conditionalpurity.fpas) valid.

## Physics simulation

[`World.Step`](../../src/fpas/std/game/physics2d.fpas) calls [`TileLayer.Classify`](../../src/fpas/std/game/physics2d/field.fpas) through an ordinary function field.
A caller can supply a classifier that reads mutable state.
The checker also needs proof that writes to collection buffers stay local.

Before declaring the step pure, verify each classifier and trace each buffer write to an isolated local value.
Repeat the [movement test](../../tests/fpas/std/game/physics2d/movement.fpas) with the original inputs and an independent world.
Check that the inputs stay unchanged and that [replay](../../tests/fpas/std/game/physics2d/replay.fpas) produces the same state at different display rates.

## Limits on call substitution

Apply these checks before extending [scalar optimization](../pascal/program-structure/compiler/native-backend.md#scalar-ssa).

- Before sharing managed results, preserve independent lifetimes and [weak reference promotion](../../tests/native/runtime/weak_arc.fpas), including arrays in closures.
- Before evaluating floating-point or decimal calls at compile time, compare [numeric results](../../tests/native/numerics/floating_formats.fpas) with runtime evaluation.
  Check signed zero, subnormal values, rounding and failures.
  External math calls still lack a deterministic result guarantee.
- Before moving or removing a call, preserve [argument evaluation, the first failure and cleanup order](../../tests/native/runtime/pureobservations.fpas).
  Include loops with zero iterations and calls that never return.
  Parallel execution also needs checks for cancellation and result order.

## Cost of repeated checks

After a private library edit on Windows, the median check time increased from 16.7 to 21.8 seconds.
Concurrent builds shared the host during the three trials.
Repeat the comparison on idle Windows and Linux hosts before attributing the difference to the checker.

Use identical sources and alternate the release compiler under test with the reference build from `0e8a6bac3`.
Start with an empty cache. Repeat the check, then change `Size + Size` to `Size * 2` in `Bits.Width`.
Record elapsed time, peak memory, cache size and the number of units checked for each run.
The repeat should check zero units. The edit should check only the changed unit when its public guarantees stay the same.

## Compiler lint findings

Run [syntax lint](../pascal/program-structure/cli/lint.md) from the repository root.

```sh
bin/fpas lint --syntax-only --limit 1000 src/fpas/compiler/compiler-semantic.fpasproj
bin/fpas lint --syntax-only --limit 1000 src/fpas/compiler/compiler-backend.fpasproj
```

The semantic project reports four namespace cycles.
The backend reports four cycles and five unused imports.
Both reports include the same two cycles in [source diagnostics](../../src/fpas/compiler/compiler/source/diagnostics/origin.fpas) and [SSA allocation](../../src/fpas/compiler/compiler/ssa/allocation/stackmaps.fpas).

- Break the two shared cycles and check both reports after each change.
- Break the other semantic cycles in [declarations](../../src/fpas/compiler/compiler/semantic/declarations/interfaces.fpas) and [call arguments](../../src/fpas/compiler/compiler/semantic/expressions/calls/borrows.fpas).
- Break the backend cycles between [verification and x64](../../src/fpas/compiler/compiler/backend/verify/entries.fpas) and between [frames and machine code](../../src/fpas/compiler/compiler/backend/x64/frames/earlyreturn.fpas).
- Check the unused imports on all targets.
  Lint flags `Program` in [WebAssembly calls](../../src/fpas/compiler/compiler/backend/wasm/calls.fpas), `Layout` in early returns and `Strings`, `Ssa` and `Op` in the [object linker](../../src/fpas/compiler/compiler/backend/x64/object/link.fpas).
- Run both commands again. Require zero errors without a baseline.
  Review the remaining warnings for missing comments, deep nesting and large directories separately.

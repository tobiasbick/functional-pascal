# Phase 2. Functional operations and collections

Use [phase 1](01-resources.md) for owned results. Start with copyable values so cursor work can proceed independently.
Keep [array algorithms](../../pascal/std/collections/arrays.md) eager and preserve [cursor snapshots](../../pascal/std/collections/iterators.md).

## 2.1. Complete lazy sequence operations

[Iterators](../../../src/fpas/std/collections/iterators.fpas) provides mapping.
[Sequences](../../../src/fpas/std/collections/sequences.fpas) provides `Take`, `Skip`, `Distinct`, `Zip` and `GroupBy`.
Keep a single public home for each operation. Use the existing cursor state model.

| Proposed operation | Contract |
| --- | --- |
| `Filter` and `FilterMap` | Advance until a predicate succeeds or a transform returns `Some`. Preserve source order. |
| `FlatMap` | Drain each inner cursor before advancing the outer cursor. Skip empty inner cursors. |
| `TakeWhile` | Stop permanently at the first false predicate. Consume that item only in the derived cursor. |
| `Chunk` | Require a positive size. Emit a final short chunk if input remains. |
| `Window` | Require a positive width. Emit overlapping full windows with a step of one. Bound working storage by width. |
| `Scan` | Start with a supplied state and emit each updated state. Empty input yields no items. |
| `Fold` | Consume the remaining input. Return the initial state for empty input. |
| `Partition` | Consume once into two ordered arrays. Evaluate the predicate once per item. |

Constructing a lazy operation must not read input. Copying a partially consumed cursor must preserve both positions.
Retained windows must keep their values after later advances. Document materialization and the cost of retaining results.

## 2.2. Compose absence and expected errors

Use the existing [option and result rules](../../pascal/language/error-handling/option-result.md).
Prototype generic unit routines before considering compiler support. Avoid a second spelling for `try` or `Unwrap`.

1. Define `Map` for present values and successes. Define `MapError` for failures.
   Invoke only the selected callback. Keep the unselected branch unchanged.
2. Define `AndThen` for a callback that returns the same container kind.
   Define `OrElse` with a deferred fallback. Pass the original cause to a result fallback.
3. Define `Zip` for two supplied values. Prefer the left error when both results fail.
   Document that argument evaluation occurs before the call.
4. Define `Collect` for a sequence of wrapped values and `Traverse` for a fallible transform.
   Preserve input order and stop reading at the first absence or failure. Return an empty success for empty input.
5. Check the `Error` constraint on generic error parameters. Document limits for concrete error values.
   Use the phase 1 transfer rule for owned successes. Reject accidental duplication in collected values.

## 2.3. Composition, persistence and memoization

- Prototype unary function composition with typed intermediate values. Check escaping captures and
  [generic callback purity](../pure-functions-gaps.md) across unit boundaries. Preserve the order of effects.
- Compare a persistent ordered map with [TreeMap](../../pascal/std/collections/treemap.md) snapshots.
  Measure changing one key across many retained versions. Count copied nodes and memory after dropping old versions.
- If path sharing reduces the measured cost, implement insertion, replacement and deletion by copying the changed path.
  Build a persistent set on the same representation. Evaluate indexed sequences separately against array snapshots.
- Specify memoization for deterministic callbacks with explicit keys and a caller-owned table.
  Defer bounded eviction to [phase 10](10-algorithms.md). Avoid hidden global state and caching failures by default.

## Acceptance

- Compare finite chains with eager array results. Test empty, singleton, nested empty and large inputs.
- Apply `Take(0)` after a transform with a counted callback. Verify zero reads and zero calls.
  Stop a generated sequence after three matches and verify the exact number of reads.
- Fork a cursor midway through a window and advance the copies in different orders.
  Compare terminal results and callback counts with independent runs.
- Compare error paths with explicit `case` expressions. Measure allocations against a direct loop and eager intermediate arrays.
  Record the decision on each persistent representation and the evidence behind it.

[Roadmap](README.md) · [Verification](verification.md)

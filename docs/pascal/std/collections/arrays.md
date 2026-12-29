# Std.Collections.Arrays

For independent CPU work use [`array.GenerateParallel`](../../language/concurrency/parallel.md#data-parallel-arrays).
For large aggregates, see the [tested partial-sum example](../../language/concurrency/parallel.md#combine-results).

Import with `uses Std.Collections.Arrays as Arrays;`.

| Call | Result |
| --- | --- |
| `Slice(Items, Start, Count)` | Copy of `Count` elements beginning at the zero-based `Start` |
| `Map(Items, Transform)` | One result of `Transform` for each input element |
| `Filter(Items, Match)` | Input values that satisfy `Match` |
| `Find(Items, Match)` | First value that satisfies `Match`, or `None` |
| `FindIndex(Items, Match)` | Zero-based index of the first match, or `None` |
| `Any(Items, Match)` | True if at least one value satisfies `Match` |
| `All(Items, Match)` | True if every value satisfies `Match` |
| `FilterMap(Items, Transform)` | Payloads of the `Some` values returned by `Transform` |
| `FlatMap(Items, Transform)` | Concatenation of the arrays returned by `Transform` |
| `Fold(Items, Initial, Combine)` | Accumulated value from applying `Combine(State, Item)` from left to right |
| `Sort(Items)` | Stable ascending sort of `Comparable` values |
| `SortBy(Items, Before)` | Stable sort using a strict weak order defined by `Before(Left, Right)` |

`Slice` allows a zero count at the end of an array. The start and count
must select a range within the array. Search, predicates, transformations,
and `Fold` visit the input from left to right. `Find`, `FindIndex`,
and `Any` stop at the first match. `All` stops at the first value that fails
the test. For an empty array, `Any` returns false and `All` returns true.

You can use `Map`, `Filter` and `Fold` in a [pure function](../../language/functions/pure.md#generic-callbacks)
when the compiler verifies the callback and the concrete value types.
An ordinary caller can pass a callback with effects. `Filter` calls its predicate once per input element.

`FilterMap` skips `None` and preserves the order of the remaining results.
`FlatMap` preserves the order of the input and of each returned array.
Both sorting routines preserve the original order of ties.
Use a [array list](arraylist.md) to accumulate an unknown number of values.

Source [Std.Collections.Arrays](../../../../src/fpas/std/collections/arrays.fpas).

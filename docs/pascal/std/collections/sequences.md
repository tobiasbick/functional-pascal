# Std.Collections.Sequences

Import with `uses Std.Collections.Sequences as Sequences;`.
Each operation reads a copy of a [cursor](iterators.md) from its current position.
The caller can continue to read the original cursor independently.
Use [Iterators.Map](iterators.md) to transform every item and [Arrays](arrays.md) for eager array operations.

## Lazy operations

Creating a cursor reads no input and calls no callback.
Each call to `Iterators.Cursor.Next` reads only what it needs for the next result.
After a cursor returns `None`, it never reads another item.

| Operation | Result |
| --- | --- |
| `Filter(Source, Match)` | Each item for which `Match(Item)` returns true |
| `FilterMap(Source, Transform)` | The value in each `Some` returned by `Transform(Item)`. Skip `None`. |
| `FlatMap(Source, Transform)` | All items of each cursor returned by `Transform(Item)`, in order. Skip empty cursors. |
| `Take(Source, Count)` | A cursor that reads at most `Count` items |
| `TakeWhile(Source, Match)` | The prefix before the first item that fails `Match`. Only the copy consumes that item. |
| `Skip(Source, Count)` | A cursor that skips `Count` items before it yields its first item |
| `Chunk(Source, Size)` | Disjoint arrays of `Size` items and a final shorter array if any items remain |
| `Window(Source, Width)` | Full arrays of `Width` items. Each window starts one item after the preceding window. |
| `Scan(Source, Initial, Combine)` | Each updated state after `Combine(State, Item)`. Empty input yields no states. |
| `Distinct(Source)` | A cursor that yields each `Equatable` value on its first occurrence |
| `Zip(Left, Right)` | A cursor that yields `Pair` records with fields `Left` and `Right` |

`Take(Source, 0)` reads no input. `Count` must be nonnegative.
`Size` and `Width` must be positive. Empty input yields no chunks or windows.
`FlatMap` finishes the current inner cursor before it reads the next outer item.
`Zip` reads the left item first and stops when either input ends.
If the right input ends first, `Zip` can read one additional left item.

## Terminal operations

These operations read all remaining input. Use `Take` to bound an infinite input first.

| Operation | Result |
| --- | --- |
| `Fold(Source, Initial, Combine)` | The final state after applying `Combine(State, Item)` in order, or `Initial` for empty input |
| `Partition(Source, Match)` | A `PartitionResult` with two arrays. `Matched` holds accepted items and `Rejected` holds the rest. |
| `GroupBy(Source, KeyOf)` | A dictionary keyed by the `Equatable` value from `KeyOf(Item)`, in first key order |

`Partition` calls `Match` once per item. Both `Partition` and `GroupBy` preserve input order within each group.

## Snapshots and storage

Copying a cursor preserves its position, including the current inner cursor, window or accumulator.
Advancing two copies can call the same callback twice for the same input. External callback effects remain observable.

- `Scan` and `Fold` keep the current state. `Fold` does not collect intermediate states.
- `Chunk` builds one array at a time. `Window` reads one new item after the first full window and creates a fresh array.
  Working storage grows with the requested size or width. Retaining `k` windows keeps `k * Width` element slots.
- `Distinct` keeps the keys it has seen. `Partition` and `GroupBy` materialize all remaining items.

## Example

```pascal run
program RunningTotals;

uses Std.Collections.Iterators as Iterators;
uses Std.Collections.Sequences as Sequences;
uses Std.Console as Console;

function Even(Item: int64): boolean;
begin
  return Item mod 2 = 0;
end function;

function Add(State: int64; Item: int64): int64;
begin
  return State + Item;
end function;

begin
  const Values: Iterators.Cursor of [int64] := Iterators.FromArray([1, 2, 3, 4, 5, 6]);
  const Totals: Iterators.Cursor of [int64] := Sequences.Scan(
    Sequences.Filter(Values, Even),
    0,
    Add
  );
  for Item: int64 in Sequences.Take(Totals, 2) do
    Console.WriteLn(Item);
  end for;
end program;

```

```text stdout
2
6
```

## Tests

The [sequence tests](../../../../tests/fpas/std/collections/sequences.fpas) compare eager and lazy results,
count reads and callback calls, fork partially consumed cursors and check invalid sizes.

Source [Std.Collections.Sequences](../../../../src/fpas/std/collections/sequences.fpas).

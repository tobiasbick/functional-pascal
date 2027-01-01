# Std.Collections.TreeSet

Import with `uses Std.Collections.TreeSet as TreeSet;`.
Use `var Items: TreeSet.Set of [int64] := TreeSet.Empty();` for an empty
set of `Comparable` values in ascending order.

`Add(var Items, Item)` inserts a value. `Contains(Items, Item)` tests
membership. `Remove(var Items, Item)` returns true when it removes a
value. `Length(Items)` counts distinct values.

`First(Items)` and `Last(Items)` read the smallest and largest values.
`Lower(Items, Item)` finds the nearest value strictly below `Item`.
`Higher(Items, Item)` finds the nearest value strictly above it.
Each returns `None` if no value matches.
`Values(Items)` returns all values in ascending order.
`Range(Items, Low, High)` returns values in order with both bounds included.
Reversed bounds give an empty array.

The set stores its values in a [TreeMap](treemap.md).

Source [Std.Collections.TreeSet](../../../../src/fpas/std/collections/treeset.fpas).

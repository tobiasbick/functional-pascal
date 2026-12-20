# Std.Collections.TreeMap

Import with `uses Std.Collections.TreeMap as TreeMap;`.
Use `var Items: TreeMap.Table of (int64, string) := TreeMap.Empty();`
for an empty map. Key types must be `Comparable`.

Use `Set(var Items, Key, Value)` to insert or replace a value.
`PutIfAbsent(var Items, Key, Value)` returns the existing value as `Some`,
or inserts `Value` and returns `None`.
`ComputeIfAbsent(var Items, Key, Compute)` returns the current value.
For a missing key, it calls `Compute(Key)` once and stores the result.
`TryGet` returns an `option` and `Contains` tests membership.
`Remove(var Items, Key)` returns true when it removes an entry.
`Length` counts entries. `Entries` returns public `Key` and `Value` fields
in ascending key order.
`Fold(Items, Initial, Combine)` passes each entry to `Combine(State, Entry)`
in ascending key order without building an array. An empty map returns
`Initial`.

`FirstEntry(Items)` and `LastEntry(Items)` return the entries at the ends
of the key order. `LowerEntry(Items, Key)` finds the nearest key strictly
below `Key`. `HigherEntry(Items, Key)` finds the nearest key strictly above
it. Each returns `None` if no entry matches.
`Range(Items, Low, High)` returns entries in ascending order with both
bounds included. Reversed bounds give an empty array.

The map stores nodes in a balanced binary search tree. Lookup, insertion,
and removal use a logarithmic number of key comparisons. Updates copy the
affected [array list pages](arraylist.md). Removed slots can hold later entries.

## Source

- [Std.Collections.TreeMap](../../../../src/fpas/std/collections/treemap.fpas)
- [Std.Collections.TreeMap.Order](../../../../src/fpas/std/collections/treemap/order.fpas)

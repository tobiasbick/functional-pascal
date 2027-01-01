# Std.Collections.LinkedHashSet

Import with `uses Std.Collections.LinkedHashSet as LinkedHashSet;`.
Create a set with `LinkedHashSet.Empty(Hash)`. The hash must give equal values
the same stable hash. The set type is `LinkedHashSet.Set of [T]` where `T` is `Equatable`.
Use `EmptyWithEquality(Hash, Equal)` to supply a custom equivalence relation.
Equal values must have the same stable hash. The first added value
represents its equivalence class.

Use `Add(var Items, Item)`, `Contains(Items, Item)`, and
`Remove(var Items, Item)`. `Length` counts distinct values.
`Values(Items)` returns the members in insertion order.

`Union(Left, Right)` returns the left members followed by new right members.
`Intersection(Left, Right)` and `Difference(Left, Right)` preserve left order.
`SymmetricDifference(Left, Right)` returns values present in exactly one set.
It returns left values followed by right values, in their original orders.
`IsSubset(Left, Right)` checks that all left values occur in the right set.
`Overlaps(Left, Right)` checks that the sets share a value.
Use the same equality relation for both inputs of a set operation.
`Overlaps` searches the smaller input and stops at the first match.
`IsSubset` stops at the first missing value.
The set uses a [hash map](linkedhashmap.md) internally.

Source [Std.Collections.LinkedHashSet](../../../../src/fpas/std/collections/linkedhashset.fpas).

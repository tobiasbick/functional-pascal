# Std.Collections.BitSet

Import with `uses Std.Collections.BitSet as BitSet;`.
Create an empty set of nonnegative indices with `BitSet.Empty()`.
`Include(var Items, Index)` sets a bit and grows storage as needed.
`Exclude(var Items, Index)` clears a bit if present.
`Get(Items, Index)` returns a boolean. Indices beyond the stored range
return false.
`Cardinality(Items)` counts the set bits. `Clear(var Items)` empties the set.
`Items.Iterate()` and `for in` read the set indices in ascending order and
skip words without set bits.

Each word holds 64 bits. Storage grows with the highest index added.
Use [LinkedHashSet](linkedhashset.md) for sparse indices with a large maximum.

Source [Std.Collections.BitSet](../../../../src/fpas/std/collections/bitset.fpas).

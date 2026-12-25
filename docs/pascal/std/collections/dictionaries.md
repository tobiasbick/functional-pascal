# Std.Collections.Dictionaries

Import with `uses Std.Collections.Dictionaries as Dictionaries;`.
The routines operate on a built-in `dict of K to V`. Keys must be `Equatable`.
Use a non-owning value type for operations that copy values.

`TryGet(Items, Key)` uses one key lookup. It returns `Some(Value)` for an
existing key and `None` for a missing key.
`Remove(var Items, Key)` returns true when it removes a key. A missing key leaves `Items` unchanged.
Removal preserves the order of the other entries. If you insert the key again, it goes last.
`Keys(Items)` and `Values(Items)` return arrays in insertion order.

The native dictionary uses a key index for larger allocations.
The native runtime can update an exclusive dictionary in place.
Removal moves later entries and adjusts their index positions. The cost can grow with the allocated capacity.
For a shared dictionary, a consuming update can reuse the storage if the key and value have identical bits.
See [exclusive values](../../program-structure/compiler/native-heap.md#exclusive-values).

Source [Std.Collections.Dictionaries](../../../../src/fpas/std/collections/dictionaries.fpas).

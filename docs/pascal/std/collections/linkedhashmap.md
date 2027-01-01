# Std.Collections.LinkedHashMap

Import with `uses Std.Collections.LinkedHashMap as LinkedHashMap;`.
For string keys, create a table with
`var Items: LinkedHashMap.Table of [string, int64] := LinkedHashMap.Empty(LinkedHashMap.HashText);`.
Use `HashInt64` for `int64` keys. For other `Equatable` keys, supply a hash
routine that gives equal keys the same stable hash.
Use `EmptyWithEquality(Hash, Equal)` to supply a custom equivalence relation.
The two routines must give stable results and every pair of equal keys must
hash to the same value.

Use `Set(var Items, Key, Value)` to insert or replace a value.
`PutIfAbsent(var Items, Key, Value)` returns the existing value as `Some`,
or inserts `Value` and returns `None`.
`ComputeIfAbsent(var Items, Key, Compute)` returns the current value.
For a missing key, it calls `Compute(Key)` once and stores the result.
`TryGet(Items, Key)` returns an `option`. `Contains` tests membership.
`Remove(var Items, Key)` returns true if the key was present.
`Length(Items)` counts entries. `Entries(Items)` returns records with public
`Key` and `Value` fields in insertion order.
`Fold(Items, Initial, Combine)` passes each live entry to
`Combine(State, Entry)` in insertion order without building an array.
An empty map returns `Initial`.

Replacing a value preserves the first stored key and its position.
Adding a removed key appends it.
The map uses open addressing. After a collision, it advances by 1, 2, 3,
and then successively larger steps. This visits every slot in a power-of-two table.
An insertion remembers the first deleted slot and keeps looking for an equal key.
With a well-distributed hash, lookups take constant time on average.
Updates copy shared pages as needed. A rebuild removes gaps and preserves entry order.
See the [collection index](README.md) for maps that sort keys and for sets.

## Source

- [Std.Collections.LinkedHashMap](../../../../src/fpas/std/collections/linkedhashmap.fpas)
- [Std.Collections.LinkedHashMap.Hashing](../../../../src/fpas/std/collections/linkedhashmap/hashing.fpasm)
- [Std.Collections.LinkedHashMap.Order](../../../../src/fpas/std/collections/linkedhashmap/order.fpas)

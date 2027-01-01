# Standard collection units

These [standard library](../README.md) units extend the built-in
[arrays and dictionaries](../../language/types/collections.md).

| Unit | Use |
| --- | --- |
| [Std.Collections.ArrayDeque](arraydeque.md) | Insert and remove at either end of a queue |
| [Std.Collections.ArrayList](arraylist.md) | Grow and edit an indexed sequence |
| [Std.Collections.Arrays](arrays.md) | Search, transform, fold, and stably sort arrays |
| [Std.Collections.ArrayView](arrayview.md) | Read a range of an array snapshot without copying its elements |
| [Std.Collections.BitSet](bitset.md) | Keep a packed set of nonnegative indices |
| [Std.Collections.Dictionaries](dictionaries.md) | Read, remove, and enumerate entries in a built-in dictionary |
| [Std.Collections.Iterators](iterators.md) | Read collection snapshots through cursors |
| [Std.Collections.LinkedHashMap](linkedhashmap.md) | Update a map that preserves insertion order |
| [Std.Collections.LinkedHashSet](linkedhashset.md) | Store distinct values in insertion order |
| [Std.Collections.LinkedList](linkedlist.md) | Prepend and remove elements from a linked sequence |
| [Std.Collections.PersistentMap](persistentmap.md) | Keep versions of an ordered map |
| [Std.Collections.PersistentSet](persistentset.md) | Keep versions of an ordered set |
| [Std.Collections.PriorityQueue](priorityqueue.md) | Remove values in priority order |
| [Std.Collections.Sequences](sequences.md) | Filter, combine, window, fold and group cursor values |
| [Std.Collections.Tree](tree.md) | Build and traverse a binary tree |
| [Std.Collections.TreeMap](treemap.md) | Update entries ordered by key |
| [Std.Collections.TreeSet](treeset.md) | Store distinct values in ascending order |

Use [Std.Bytes](../bytes.md) for a packed byte buffer.
Collection buffers store non-owning values. A copy is a snapshot.
Updates preserve the contents of existing snapshots.

Source [SDK collection manifest](../../../../src/fpas/std/core.fpasproj).

## Tests

[Collection traversal tests](../../../../tests/fpas/std/collectiontraversal.fpas)
check search, transformations, and fold order.

The [collection tests](../../../../tests/fpas/std/collections.fpas) cover
growth, snapshots, order, and dictionary ownership cleanup.
The [collection update tests](../../../../tests/fpas/std/collectionupdates.fpas)
check array views, list edits, map navigation, and set operations.

```sh
bin/fpas test --filter Tests.Fpas.Std.Collection tests/fpas/compiler/unit/compiler-tests.fpasproj
```

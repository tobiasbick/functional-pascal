# Std.Collections.Iterators

Import with `uses Std.Collections.Iterators as Iterators;`.
`Cursor of T` holds a position in a sequence of non-owning values of type `T`.
`Cursor.Next(var Source)` advances the cursor `Source` and returns `Some(Item)`
or `None`. After the first `None`, later calls return `None`.
Copy a cursor to save its position.

`Iterable of T` is a [user-defined constraint](../../language/types/constraints.md)
with one method, `Iterate(Self): Cursor of T`. Each standard collection and
`Cursor of T` satisfy it. A record of your own satisfies it with
`record is Iterators.Iterable of T` and a public `Iterate` method.
For a routine with `of (Items, T)`, add `where Items: Iterators.Iterable of T;` after the heading.

Call `Items.Iterate()` on an `Iterable` value or `FromArray(Items)`
on an array. A standard collection cursor holds a snapshot of the contents.
A [`for in` loop](../../language/control-flow/loops.md#for-in) over an
`Iterable` value normally advances its own copy of the cursor. For `ArrayView`,
`ArrayList` and `ArrayDeque`, the native compiler can read the snapshot by
index directly. Explicit `Iterate()` calls still return cursors. A loop with `break`
stops reading at the last item it processed.

| Collection | Cursor items and order |
| --- | --- |
| [ArrayDeque](arraydeque.md) | Values from front to back |
| [ArrayList](arraylist.md) and [ArrayView](arrayview.md) | Values in index order |
| [BitSet](bitset.md) | Set indices in ascending order |
| [LinkedHashMap](linkedhashmap.md) | Live `Entry` records in insertion order |
| [LinkedHashSet](linkedhashset.md) | Values in insertion order |
| [LinkedList](linkedlist.md) | Values from head to tail |
| [PriorityQueue](priorityqueue.md) | Values in the order that `Pop` returns them |
| [Tree](tree.md) | Arena `Node` records in insertion order |
| [TreeMap](treemap.md) | `Entry` records in ascending key order |
| [TreeSet](treeset.md) | Values in ascending order |

## Choosing a reader

- Use `FromArray(Items)` to read an array snapshot or `Indexed(Count, ReadAt)`
  to read consecutive positions starting at zero.
- Use `Cursor.Positioned(Initial, Advance)` when an `int64` identifies the next
  step. `Advance(var At)` can skip gaps, as it does for bit sets and insertion-ordered
  hash tables. Copies share the reader but each stores its own position.
- `Cursor.Linked(First)` follows an `option of Link of T` chain. Each link holds
  an `Item` and an optional `Next`. Each cursor keeps its own next link and shares
  the rest of the chain with the [linked list](linkedlist.md).
- Use `Cursor.Start(Initial, ReadNext)` for arbitrary state such as a tree
  traversal stack. `ReadNext(var State)` advances a local copy. The native
  compiler keeps the reader and [state](../../program-structure/compiler/native-layout.md#cursor-state)
  separate. Each successful step stores a new snapshot without creating another
  reader closure. The bootstrap compiler uses a closure to retain the snapshot.
  Both preserve the same copy semantics.

Return `Some(Item)` from `Advance` or `ReadNext` for each item and `None` at
the end. Keep the position in the supplied state so copies advance independently.

`Map(Source, Transform)` and `Source.Mapped(Transform)` start at the current
position and transform items on demand without advancing the original cursor.
For positioned inputs the mapped cursor reuses its reader across steps.
Mapping an exhausted cursor never calls the reader or transform.

When a reader uses an indirect call, a [parallel initializer](../../language/concurrency/parallel.md)
can use that call only if the compiler can prove its effects.

See [Sequences](sequences.md) for operations that combine and limit cursors.

## Tests

Both compilers [build and run the same collection program](../../../../tests/bootstrap/collection_iteration.fpas).
It checks that a nested update through a borrowed record leaves an earlier snapshot unchanged.
The [constraint program](../../../../tests/bootstrap/constraints.fpas) iterates over a user record.
The [test unit](../../../../tests/bootstrap/collectioniteration.fpas)
also checks that both compilers reject invalid collection loops.

Source [Std.Collections.Iterators](../../../../src/fpas/std/collections/iterators.fpas).

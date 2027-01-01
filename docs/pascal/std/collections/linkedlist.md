# Std.Collections.LinkedList

Import with `uses Std.Collections.LinkedList as LinkedList;`.
Use `var Items: LinkedList.List of [int64] := LinkedList.Empty();`
for an empty singly linked list.

`AddFirst(var Items, Item)` prepends an element. It shares the existing
chain with snapshots. `AddLast(var Items, Item)` appends an element.
`First(Items)` and `Last(Items)` read the elements at the ends.
`RemoveFirst(var Items)` and `RemoveLast(var Items)` return the removed
element. The read and remove operations use `option of [T]` and return
`None` on an empty list.

`Length(Items)` counts elements. `Values(Items)` returns an array in list
order. Reading the last element walks the chain. Appending and removing
the last element rebuild the chain. Use [ArrayDeque](arraydeque.md) for
frequent updates at both ends.

Source [Std.Collections.LinkedList](../../../../src/fpas/std/collections/linkedlist.fpas).

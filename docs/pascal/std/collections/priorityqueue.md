# Std.Collections.PriorityQueue

Import with `uses Std.Collections.PriorityQueue as PriorityQueue;`.
Create a `PriorityQueue.Queue of [T]` with `Empty(Before)`.
The callback defines a strict weak order. An item that compares before
another item has higher priority.

Use `Push(var Items, Item)` to add a value. `TryPeek(Items)` reads the
highest-priority value. `Pop(var Items)` also removes that value.
Both return `None` for an empty queue. `Length` returns the element count.

The queue stores a binary heap in one array. A push or pop visits at most
one path through the heap. Items with equal priority can appear in any order.
`Count` gives the number of occupied slots in `Items`. A pop clears the
vacant slot so it can release the removed value. The queue reuses spare slots
and releases the array when the queue becomes empty.

Source [Std.Collections.PriorityQueue](../../../../src/fpas/std/collections/priorityqueue.fpas).

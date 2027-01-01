# Std.Collections.ArrayDeque

Import with `uses Std.Collections.ArrayDeque as ArrayDeque;`.
Use `var Items: ArrayDeque.Queue of [int64] := ArrayDeque.Empty();` to create an empty queue.

Use `PushFront` or `PushBack` to add a value. `TryPeekFront` and `TryPeekBack`
read the value at the chosen end. `PopFront` and `PopBack` also remove that value.
Read or removal from an empty queue returns `None`. `Length` returns its element count.

Use `PushBack` and `PopFront` for a first-in, first-out queue. The deque uses a
circular buffer backed by an [array list](arraylist.md). The first push allocates 16
slots. When the buffer fills, the next push doubles its capacity and copies
the live elements in queue order. Pushing beyond `ArrayList.MaxLength` fails.

Source [Std.Collections.ArrayDeque](../../../../src/fpas/std/collections/arraydeque.fpas).

# Std.Collections.ArrayList

Import with `uses Std.Collections.ArrayList as ArrayList;`.
Use `var Items: ArrayList.Buffer of [int64] := ArrayList.Empty();` for an empty buffer.
Add a value with `Append(var Items, Item)`.
`Length` returns the number of values. `Get` and `Set` take zero-based
indices smaller than `Length`.
`Insert(var Items, Index, Item)` inserts one value before `Index`.
`InsertAll(var Items, Index, Values)` inserts an array of values in order.
Use `Index = Length(Items)` to append.
Read the length before you pass `var Items` to an insertion.
`RemoveAt(var Items, Index)` returns the removed value.
`RemoveRange(var Items, Start, Count)` removes `Count` consecutive values.
An empty range may start at `Length(Items)`.
`Clear(var Items)` removes all values and keeps the planned capacity.

`Pop(var Items)` removes the last value and returns it as an `option`.
An empty buffer returns `None`. `Finish(Items)` returns an array in index order.
`Fold(Items, Initial, Combine)` applies `Combine(State, Item)` in index order
directly over the buffer. An empty buffer returns `Initial`.

The tail holds up to 32 values. Each page starts with room for 16 complete
arrays of 32 values each. When the index of full pages reaches twice the
number of arrays per page, the next page allocation combines pairs of pages.
The arrays keep their values. `Set` updates the tail or the path to one
element in a page.
Existing snapshots keep their values. The runtime can reuse exclusive
storage and skip copies for unchanged fields. Insertion and removal
reuse complete pages before the edit and rebuild the affected range.

`Reserve(var Items, Count)` takes a count from zero through `MaxLength`. It
raises the planned capacity if necessary and rounds up to a multiple of 32.
`Append` allocates pages as the buffer fills. `Capacity(Items)` reports the
planned capacity. `Pop` keeps that capacity. The buffer holds up to
`MaxLength` elements.
Use the [collection index](README.md) to choose a queue, map, or set.

Source [Std.Collections.ArrayList](../../../../src/fpas/std/collections/arraylist.fpas).

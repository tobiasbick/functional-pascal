# Std.Collections.ArrayView

For an independent array or direct iteration, use [inclusive slices](../../language/types/arrays.md#inclusive-slices).

Import with `uses Std.Collections.ArrayView as ArrayView;`.
`ArrayView.View.Slice(Items, Start, Count)` returns a `View of T` of
`Count` consecutive values from a zero-based array index. The view holds
the original array snapshot. It copies no elements and remains usable
after the caller updates or replaces the array.

`View.Length()` reports the number of elements. `View.Get(Index)` reads
an element at a zero-based index within the view.
`View.Fold(Initial, Combine)` calls `Combine(State, Item)` in order.
An empty view may start at the array length. Its fold returns `Initial`.
An invalid range or element index fails with `FP5104`.

Use [Arrays.Slice](arrays.md) to create a separate array.

A view is read-only. To change an element, pass `var Items[Index]` to a
routine or assign `Items[Index]` directly. See
[var parameters](../../language/functions/var-parameters.md#exclusivity-and-overlap-checks).

```pascal run
program ReadArrayView;

uses Std.Collections.ArrayView as ArrayView;
uses Std.Console as Console;

begin
  var Readings: array of string := ['low', 'normal', 'high'];
  const Middle: ArrayView.View of string := ArrayView.View.Slice(Readings, 1, 1);
  Readings[1] := 'unknown';
  Console.WriteLn(Middle.Get(0));
end;

end program;

```

```text stdout
normal
```

Source [Std.Collections.ArrayView](../../../../src/fpas/std/collections/arrayview.fpas).

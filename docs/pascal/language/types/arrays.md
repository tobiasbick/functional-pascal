# Arrays

`array of T` stores elements of one type. A literal such as `[1, 2, 3]` uses the expected element type or the first element's type.
An empty literal `[]` requires an expected array type.
In an `array of Std.Text.Format.Argument` literal, the compiler wraps each value in its matching [format argument](../../std/text/format.md#composite-formatting).
The literal accepts strings, characters, booleans, primitive numbers and complex numbers.

| Expression | Result |
| --- | --- |
| `Items.Length()` | Element count as `int64` |
| `Items[I]` | Element at zero-based `int64` index `I` |
| `Left + Right` | Concatenation of two dynamic arrays with the same element type |
| `Value in Items` | Whether an element equals `Value`. The element type must satisfy [`Equatable`](generics.md#type-constraints). |

Access outside the index range fails at runtime. A writable array permits element assignment and a [`var` borrow](../functions/var-parameters.md).
Use a [`for in` loop](../control-flow/loops.md#for-in) to visit elements in index order.

## Inclusive slices

`Items[First..Last]` returns an `array of T` with both endpoints included.
Indices are zero-based `int64` values. A reversed range such as `Items[5..2]`
is empty, even when the source has fewer than six elements. For a nonempty
range, both indices must be in bounds. Otherwise execution fails with
`FP5103` before any element is read.

```pascal run
program SliceDemo;

uses Std.Console as Console;

begin
  const Items: array of int64 := [10, 20, 30, 40];
  var Part: array of int64 := Items[1..2];
  Part[0] := 99;
  for N: int64 in Items[1..2] do
    Console.WriteLn($"{N}");
  end for;
end;

end program;

```

```text stdout
20
30
```

A slice stored in a variable is independent of its source and starts at index
zero. A slice of a fixed array also has dynamic length. A slice expression
cannot be assigned to or passed as a `var` argument. Arrays of owned values
cannot be sliced.

A direct [for loop](../control-flow/loops.md#for-in) over a slice visits
the selected indices of the source snapshot without allocating a temporary
array. Use [ArrayView](../../std/collections/arrayview.md) to keep a read-only
view for later use. Its `Slice` method takes a start and a **count**.

See the [shared fixture](../../../../tests/fpas/compiler/ranges.fpas) and
[compiler tests](../../../../tests/bootstrap/ranges.fpas).

## Fixed arrays

`array of T length N` is a value type with exactly `N` elements.
`T` must be a [C-compatible type](../../std/interop-c.md#c-compatible-types).
`N` must be an `int64` constant expression. Each intermediate result must fit in `int64`.
Use a positive length for array values. Only a [flexible C array member](../../std/interop-c.md#raw-operations) or a `cpointer` target can have length zero.
A literal in a fixed-array context must contain exactly `N` elements.

```pascal fragment=body
  const Bytes: array of uint8 length 3 := [70, 70, 73];
  var Copy: array of uint8 length 3 := Bytes;
  Copy[0] := 67;
```

Indexing uses zero-based `int64` indices and checks the bounds at run time.
Use `Length()` to get `N` or `for in` to visit the elements in order.
Equality compares the elements when the element type supports equality.

A `length` clause applies to the nearest `array of` that has no length.
`array of array of uint8 length 4 length 2` has two rows of four bytes.
A fixed array type has a different identity from a dynamic array type or a
fixed array type with a different length. You cannot concatenate fixed arrays with `+`.

## Array factories

| Call | Behavior |
| --- | --- |
| `array.CreateFilled(Count, Value)` | Returns `Count` copies of a non-owning value. |
| `array.Generate(Count, Item)` | Calls `Item(Index)` in order from zero through `Count - 1`. |
| `array.GenerateParallel(Count, Item)` | Computes each index once and returns the elements in index order. |

All three factories take an `int64` count. Zero produces an empty array without a generator call. A negative count fails with `FP5101`.
The compiler accepts positional or named arguments. It infers `T` from the arguments or expected result.
`array.CreateFilled` and `array.Generate` can also supply a [callable value](../functions/closures.md) with a matching signature.

Call `array.GenerateParallel` directly. Its `Item` takes one `int64` by value and returns a non-owning element.
The compiler checks the callback even for an empty array. See [CPU workers and serial execution](../concurrency/parallel.md#data-parallel-arrays).
The [factory tests](../../../../tests/fpas/runtime/generate-parallel.fpas) cover nested arrays, ordering, and cancellation.

If `array.Generate` returns resources, bind the array with `using const`.
You can [borrow one element](../error-handling/resources.md#ownership-and-borrowing-rules) for a routine call.
You cannot copy a slice of resource elements.
If construction fails, the runtime releases the completed elements in reverse order.
Inside a [parallel initializer](../concurrency/parallel.md), the compiler checks the generator's effects.

The [factory example](../../../../tests/fpas/compiler/array_factories.fpas) uses `array.CreateFilled` and `array.Generate`.
The [resource example](../../../../tests/fpas/compiler/owned_array_factories.fpas) generates owned elements.

[Types](README.md)

## Change a copy

The assignment updates the second array. The original still contains the first reading.

```pascal run
program Readings;

uses Std.Console as Console;
uses Std.Text.Format as Format;

begin
  const Original: array of int64 := [4, 8];
  var Copy: array of int64 := Original;
  Copy[0] := 9;

  Console.WriteLn(Format.Int64(Original[0], Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(Copy[0], Format.Radix.Decimal));
end;

end program;

```

```text stdout
4
9
```

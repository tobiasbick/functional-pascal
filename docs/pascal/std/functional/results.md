# Std.Functional.Results

Import with `uses Std.Functional.Results as Results;`.
Use these operations to combine [results](../../language/error-handling/option-result.md) and preserve the cause of a failure.
Use [Options](options.md) for absence without a cause.

| Operation | Success | Failure |
| --- | --- | --- |
| `Map(Source, Transform)` | Return `Ok(Transform(Item))` | Preserve the error |
| `MapError(Source, Transform)` | Preserve the value | Return `Error(Transform(Cause))` |
| `AndThen(Source, Next)` | Return the result from `Next(Item)` | Preserve the error |
| `OrElse(Source, Fallback)` | Preserve the value | Return the result from `Fallback(Cause)` |
| `Zip(Left, Right)` | Return `Ok` with a [pair](../collections/sequences.md) of `Left` and `Right` payloads | Return the left error if both fail, otherwise the only error |

Each selected callback runs once. The fallback can recover or return a different error family.
Both arguments to `Zip` are evaluated before the call. Use `AndThen` to defer a dependent operation.

## Error types and resources

Each generic error parameter requires the [Error constraint](../../language/types/generics.md#type-constraints).
`MapError` and `OrElse` can change the error family. `AndThen` and `Zip` use one family throughout.
FPAS also accepts concrete types such as `result of (int64, string)`.
A string does not satisfy `Error`. Match such a result with `case` or convert its cause to an error family at the boundary.

Passing a named resource to a function borrows it. `MapError` cannot transfer the success payload of a named resource result.
For a fresh resource, match the acquisition call directly, including a call to `Results.AndThen` that creates a handle.
End the unguarded success arm with `return Ok(H);` and convert the cause in the error arm.
See [transfer a successful result](../../language/error-handling/resources.md#transfer-a-successful-result).

## Read a cursor

`Collect(Source)` reads a [cursor](../collections/iterators.md) of results.
`Traverse(Source, Transform)` calls `Transform(Item)` once per visited item and expects a result.
Both read a copy from the current position. They stop at the first failure and return its cause.
Earlier callback effects remain observable. Success gives an array in input order. Empty input gives `Ok` with an empty array.
The output holds all successful values. Neither operation can collect owned resources.

## Example

```pascal run
program CheckBatch;

uses Std.Collections.Iterators as Iterators;
uses Std.Console as Console;
uses Std.Functional.Results as Results;

type InputError = error
  Negative(Value: int64);
end error;

function DoubleValue(Item: int64): result of (int64, InputError);
begin
  if Item < 0 then
    return Error(InputError.Negative(Item));
  end if;

  return Ok(2 * Item);
end function;

begin
  const Input: Iterators.Cursor of int64 := Iterators.FromArray([1, -2, -3]);
  case Results.Traverse(Input, DoubleValue) of
    when Ok(const Values: array of int64):
      Console.WriteLn(Values.Length());
    when Error(InputError.Negative(const Value: int64)):
      Console.WriteLn(Value);
  end case;
end;

end program;

```

```text stdout
-2
```

## Tests

The [result tests](../../../../tests/fpas/std/functional/results.fpas) check callback counts, error selection and cursor reads.
The [compiler tests](../../../../tests/fpas/compiler/conformance/language/composition.fpas) check error constraints,
resource transfers and rejection of owned elements.

Source [Std.Functional.Results](../../../../src/fpas/std/functional/results.fpas).

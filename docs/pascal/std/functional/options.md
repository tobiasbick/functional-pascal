# Std.Functional.Options

Import with `uses Std.Functional.Options as Options;`.
Use these operations to combine [optional values](../../language/error-handling/option-result.md) without inventing a default.
Use [Results](results.md) when a caller needs the cause of a failure.

| Operation | Present input | Absent input |
| --- | --- | --- |
| `Map(Source, Transform)` | Wrap the result of `Transform(Item)` in `Some` | Return `None` |
| `AndThen(Source, Next)` | Return the option from `Next(Item)` directly | Return `None` |
| `OrElse(Source, Fallback)` | Return `Source` | Call `Fallback()` and return its option |
| `Zip(Left, Right)` | Return `Some` with a [pair](../collections/sequences.md) of `Left` and `Right` payloads | Return `None` if either argument is absent |

Each selected callback runs once. Pass a function to `OrElse` to defer the fallback work.
Both arguments to `Zip` are evaluated before the call, even when the left argument is absent.
Give a bare `None` a type if the compiler cannot infer the payload.

## Read a cursor

- `Collect(Source)` reads a [cursor](../collections/iterators.md) of options.
- `Traverse(Source, Transform)` calls `Transform(Item)` once per visited item. It expects an option.

Both operations read a copy from its current position and stop at the first `None`.
They return `Some` with an array in input order on success. Empty input gives a present empty array.
The array holds all successful values. Use non-owning elements.
Use [Sequences.FilterMap](../collections/sequences.md) to skip absent values and continue reading.

## Example

```pascal run
program ChooseName;

uses Std.Console as Console;
uses Std.Functional.Options as Options;

function DefaultName(): option of string;
begin
  return Some('guest');
end function;

function Welcome(Name: string): string;
begin
  return 'Hello ' + Name;
end function;

begin
  const Name: option of string := None;
  Console.WriteLn(Options.Map(Options.OrElse(Name, DefaultName), Welcome).Unwrap());
end;

end program;

```

```text stdout
Hello guest
```

## Tests

The [option tests](../../../../tests/fpas/std/functional/options.fpas) cover callback counts, eager arguments,
empty input, snapshots and early termination.

Source [Std.Functional.Options](../../../../src/fpas/std/functional/options.fpas).

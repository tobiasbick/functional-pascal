# Generic data types and constraints

Records, enums, and error families may declare one or more generic type
parameters using `of`:

```pascal fragment=declarations
type Box of [T] = record
  Value: T;
end record;

type Pair of [K, V] = record
  where K: Equatable;

  Key: K;
  Value: V;
end record;

type Item of [T] = enum
  Present(Value: T);
  Missing;
end enum;
```

## Type applications and inference

- In type positions (annotations, aliases, fields, signatures), apply arguments
  with `of`: `Box of [int64]`, `Pair of [string, int64]`.
  Enclose every type argument list in square brackets, including `option of [T]` and `result of [T, E]`.
  Use `array of T`, `dict of K to V`, and `cpointer of T` for the built-in type forms.
- Record and enum constructors use the plain type name (`Box(Value := 1)`,
  `Item.Present(42)`) and infer type arguments from fields, payloads, and expected
  type. Explicit type arguments on constructor expressions are not allowed.
- A fieldless variant takes its type arguments from the expected type. In
  `const Next: Item of [int64] := Item.Missing;`, `Item.Missing` has type
  `Item of [int64]`. Returns, assignments, arguments, collection elements, and
  field values supply an expected type.
- Generic declarations can be exported (`public`) from units and instantiated by
  importers.

Generic records and enums can refer to their own type applications. See
[recursive data types](recursive.md) for termination rules and examples.

## Type constraints

Put each [`where` clause](constraints.md#constrain-a-type-parameter) inside the type before its first member.
Keep the optional `is` list on the record heading.
Indent each clause by two spaces and end it with a semicolon.
Leave a blank line after the last clause.
Combine requirements for one parameter with commas, as in `where T: Numeric, Printable;`.
Every requirement must hold.

| Constraint | Satisfied by | Implies |
| --- | --- | --- |
| *(none)* | Any concrete type | — |
| `Equatable` | Types without resources or callables (including compounds whose fields are `Equatable`) | `Printable` |
| `Comparable` | Numeric types, `char`, `string`, fieldless enums, subranges and distinct types based on numbers or strings | `Equatable`, `Printable` |
| `Integral` | Signed and unsigned integer types from 8 through 128 bits | `Numeric`, `Comparable`, `Equatable`, `Printable` |
| `Numeric` | `int8`..`int128`, `uint8`..`uint128`, `float16`..`float128`, `decimal` | `Comparable`, `Equatable`, `Printable` |
| `Printable` | Non-owning, non-callable types (including error families) | — |
| `Error` | Native `error ... end error` families (and `Fs.IoError`) | `Printable` |

- Use `where T: Printable;` for [interpolation](../basics/interpolation.md) or to pass a generic value to [Std.Console](../../std/console.md#example).
  The compiler checks the fields and payloads. You need no formatting method.
- A type parameter can also require a [user-defined constraint](constraints.md),
  such as `where Items: Iterators.Iterable of [T];`.
- `dict of K to V` requires `where K: Equatable;`.
- `result of [T, E]` with a generic error parameter requires `where E: Error;`.
- Cast a subrange argument to `int64` before passing it to a `Numeric` parameter.
  For a [distinct numeric type](distinct-types.md), cast the argument to its base type.
- For the position in a routine, see [generic routines](../functions/generic-routines.md).

The [generic tests](../../../../tests/fpas/compiler/conformance/language/generics.fpas) check constraints and type inference. See [types](README.md) for record and enum syntax.

## Store two element types

Each annotation determines the type of the field and the constructor argument.

```pascal run
program Boxes;

uses Std.Console as Console;

type Box of [T] = record
  public Value: T;
end record;

begin
  const Label: Box of [string] := Box(Value := 'size');
  const Size: Box of [int64] := Box(Value := 4);
  Console.WriteLn(Label.Value);
  Console.WriteLn(Size.Value);
end program;

```

```text stdout
size
4
```

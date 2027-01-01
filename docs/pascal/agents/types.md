# Types and units

Use these rules for records, methods, enums, error families, generics, and units.
See the [agent reference](README.md) for other tasks.

## Records and methods

Records are nominal value types constructed with named fields:
`Point(X := 1, Y := 2)`. Fields with defaults (`Y: int64 := 0;`) may be omitted.
Produce a modified copy with `P with (X := 10)`. A `var` record also
allows field assignment (`P.X := 10;`).

Declare methods inside `record ... end record`:
- **Static methods** use `static function` / `static procedure` (no `Self`) and
  are called through the type (`Point.Create(1, 2)`).
- **Instance methods** declare read-only `Self: RecordType` as their first
  parameter and are called on values (`P.Shift(3)`).
- **Resource cleanup**: at most one `release procedure Cleanup(Self: T);` per
  record (taking only `Self`, non-static, non-generic). Any record (or aggregate)
  with a release procedure is a resource managed with `using const`.

## Enums and error families

- **Fieldless enums** (`type Phase = enum Ready; Busy = 10; Done; end enum;`)
  assign unique `int64` backing values (starting at `0`, incrementing by `1`,
  restarting after explicit `= N`), support ordering and `case` ranges, and are
  qualified as `Phase.Ready`.
- **Payload enums** (`type Packet = enum Empty; Data(Count: int64; Text: string); end enum;`)
  forbid explicit backing values and construct payload variants positionally or
  with labels in declaration order (`Packet.Data(2, 'hi')` or `Packet.Data(Count := 2, Text := 'hi')`).
- **Error families** (`type InputError = error Bad(Line: int64) = 'bad input'; end error;`)
  are closed nominal error types whose optional message is one nonempty quoted
  string. Ordinary fields must satisfy `Printable`; a `Cause` field requires an
  error family or `E: Error`.

## Generics and domain types

Generic records, enums, and error families use `of`:
`type Box of [T] = record Value: T; end record;`, `type Pair of [K, V] = ...`.
Type applications write `Box of [int64]` or `Pair of [string, int64]`.
Constructors infer type arguments from fields, payloads, or expected type.

Constraints are `Equatable`, `Comparable`, `Numeric`, `Integral`, `Printable`, and `Error`
(`Numeric` implies `Comparable` and `Printable`; `Comparable` implies
`Equatable`; `Equatable` and `Error` imply `Printable`).
`Integral` implies `Numeric` and accepts only signed and unsigned integers.
Use `where T: Printable;` to pass a value to [`Console.WriteLn`](../std/console.md#example)
or insert it in [`$'Item: {Value}'`](../language/basics/interpolation.md).
Callables and owned values fail this constraint.
Use [Std.Math.Complex](../std/math/complex.md) for complex numbers. Use complex values for both `Z` and `Point` in `Z * Z + Point`. Complex numbers have no ordering and do not satisfy `Numeric`.

Use [Std.Math.Integer](../std/math/integer.md#explicit-overflow-handling) for
wrapping arithmetic or a checked `option` result.
A [user-defined constraint](../language/types/constraints.md) lists method
signatures: `type Shape = constraint function Area(Self: Shape): int64; end constraint;`.
A record satisfies it with `type Square = record is Shape ... end record;` and
public, non-generic methods that match. With `Item: Shape` and `Value: Item`,
call `Value.Area()`. To call `Item.Create(0)`, require a constraint that
declares a [static factory](../language/types/constraints.md#declarations).
In a generic type, put each `where` clause on its own line before the first member.
For example, after `type Box of [T] = record`, indent `where T: Shape, Equatable;` by two spaces.
Keep any `is` list on the record heading. See [type constraints](../language/types/generics.md#type-constraints).

- **Type alias**: `type Count = int64;` (transparent).
- **Distinct type**: `type UserId = distinct int64;` (nominal identity over a
  numeric type, `string`, or `boolean`). Wrap with `cast 7 as UserId` and
  unwrap with `cast Id as int64`.
- **Subrange**: `type Percent = int64 range 0..100;` (inclusive compile-time `int64` bounds;
  checks bounds on construction, assignment, and counted `for`).

## Recursive types

A record field or enum payload can refer to its own type or to a type declared
later in the same unit. Give each recursive cycle a finite case, such as `None`,
an empty array, or a base variant. Generic recursion must produce a finite set
of type layouts. See [recursive data types](../language/types/recursive.md).

## Units, imports and visibility

A unit starts with `unit Qualified.Name;` and ends with `end unit;`. The SDK reserves
the `Std` namespace. Put `unit App.Math;` in a file whose path ends with `app/math.fpas`.
Import each unit in a separate clause, such as `uses App.Math as Math;`.
Access exports only through `Alias.Name` (enum variants: `Alias.Type.Variant`).
Omit `public` on top-level declarations in a program. Only units can export declarations.
Each unit declaration is private unless marked `public`.
A record field or method is private unless marked `public`, in a program and in a unit.
Free routines and methods in the declaring unit or program can access private members.
Importers can access only public members.

<!-- repository-only -->
The [geometry unit](../../../tests/fpas/compiler/record-methods/geometry.fpas) declares record methods and marks exported members `public`.
The [program](../../../tests/fpas/compiler/record-methods/main.fpas) imports that unit through an alias.

Details: [records](../language/types/records.md), [enums](../language/types/enums.md),
[generics](../language/types/generics.md), [domain types](../language/types/domain-types.md),
and [units](../program-structure/projects/units.md).
<!-- /repository-only -->

## Check a record update

Check both values after the update.

```pascal run
program AgentTypes;

uses Std.Console as Console;
uses Std.Test.Assert as Assert;

type Position = record
  public Row: int64;
end record;

begin
  const Old: Position := Position(Row := 2);
  const New: Position := Old with (Row := Old.Row + 1);
  Assert.Equal(2, Old.Row);
  Assert.Equal(3, New.Row);
  Console.WriteLn('ok');
end program;

```

```text stdout
ok
```

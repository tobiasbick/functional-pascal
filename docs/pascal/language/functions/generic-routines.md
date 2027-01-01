# Generic routines

Write the type parameters after the routine name in square brackets.
Use `of [T]` for one parameter and `of [T, U]` for two. This syntax applies to
functions, procedures, record methods, and nested routines.
Choose type parameter names distinct from visible types and unit aliases.
Put one `where` clause per constrained parameter after the heading and before contracts.
End the heading with a semicolon. Write each clause on its own line with its own semicolon.
Separate [requirements](../types/constraints.md#constrain-a-type-parameter) with commas, as in `where T: Shape, Equatable;`.

```pascal fragment=declarations
function MaxValue of [T](Left: T; Right: T): T;
where T: Comparable;
begin
  if Left >= Right then
    return Left;
  end if;

  return Right;
end function;
```

## Type inference and specialization

- Call a generic routine by name, as in `MaxValue(2, 4)`. The compiler infers
  the type arguments from the receiver, call arguments, and expected result type.
- Each generic routine body is type-checked against its declared constraints
  (`Equatable`, `Comparable`, `Numeric`, `Integral`, `Printable`, `Error`, or a
  [user-defined constraint](../types/constraints.md)) and specialized on demand
  for concrete argument types.
- Generic routines may be exported (`public`) from units and called across unit
  boundaries.

## Constraints in generic bodies

- Operations inside a generic body must be valid for every type satisfying the
  parameter's declared constraint.
- `T: Numeric` supports `+`, `-`, `*`, and comparisons.
- `T: Integral` also supports `div`, `mod`, bitwise operations and shifts.
  Use `cast 1 as T` for a typed shift count. Unary minus requires a signed
  type. The `/` operator requires a floating-point or decimal type.

See [generic data types](../types/generics.md) for the full constraint hierarchy.

The [generic routine example](../../../../tests/fpas/compiler/generics.fpas) specializes routines with concrete types. See [functions and procedures](README.md) for declarations and calls.

## Reuse a comparison

The calls specialize the same routine for integers and strings.

```pascal run
program Minimum;

uses Std.Console as Console;

function Smaller of [T](A: T; B: T): T;
where T: Comparable;
begin
  if A < B then
    return A;
  end if;

  return B;
end function;

begin
  Console.WriteLn(Smaller(7, 3));
  Console.WriteLn(Smaller('pear', 'apple'));
end program;

```

```text stdout
3
apple
```

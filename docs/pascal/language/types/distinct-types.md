# Distinct types

A `distinct` declaration creates a nominal type over a number, `string`, or `boolean`. A transparent alias can name the base type.

```pascal fragment=declarations
type UserId = distinct int64;

type Meters = distinct int64;

type Email = distinct string;
```

Wrap an `int64` with `cast Value as UserId`. Unwrap the value with `cast Id as int64`. Change integer width in a separate cast.

Two values of the same distinct type support equality. Ordering requires an ordered base type.
For a numeric base, arithmetic preserves the distinct type. Both operands must have that same type.
For example, if `Distance` has type `Meters`, then `Distance + (cast 1 as Meters)` also has type `Meters`.
Use `UserId(Constant)` or a named constant in a [pattern](../pattern-matching/syntax.md).

The [domain-type tests](../../../../tests/fpas/compiler/types_extra.fpas) check integer, string, and boolean values.

[Types](README.md)

## Keep identifiers separate

Pass the identifier directly to `Console.WriteLn`. It displays the underlying integer.

```pascal run
program Ticket;

uses Std.Console as Console;

type TicketId = distinct int64;

procedure PrintTicket(Id: TicketId);
begin
  Console.WriteLn(Id);
end procedure;

begin
  const Number: int64 := 23;
  const Id: TicketId := cast Number as TicketId;
  PrintTicket(Id);
end;

end program;

```

```text stdout
23
```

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

Convert the identifier back to its base type at the output boundary.

```pascal run
program Ticket;

uses Std.Console as Console;
uses Std.Text.Format as Format;

type TicketId = distinct int64;

procedure PrintTicket(Id: TicketId);
begin
  Console.WriteLn(Format.Int64(cast Id as int64, Format.Radix.Decimal));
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

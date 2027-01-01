# Enums and error families

## Fieldless enums

```pascal fragment=declarations
type Phase = enum
  Ready;
  Busy = 10;
  Done;
end enum;
```

- Backing values are `int64`. Implicit values start at `0` and increment by `1`;
  an explicit `= N` (unsigned integer literal fitting in `int64`) restarts the
  sequence (`Done` has backing value `11`).
- All backing values in an enum must be unique.
- Access variants through the type name: `Phase.Ready` (or `Alias.Phase.Ready`
  for an imported unit).
- Fieldless enums support equality, ordering (`<`, `<=`, `>`, `>=` by backing
  value), and `case` ranges (`when Phase.Ready..Phase.Done:`).

## Payload enums

```pascal fragment=declarations
type Packet = enum
  Empty;
  Data(Count: int64; Text: string);
end enum;
```

- Variants may mix fieldless members and members with typed payload fields
  separated by `;`.
- If any variant declares fields, no variant in that enum may declare an
  explicit backing value.
- Fieldless variants take no parentheses (`Packet.Empty`).
- Supply payload arguments in declaration order. Put positional arguments before named arguments,
  as in `Packet.Data(2, Text := 'hi')`.

See [recursive data types](recursive.md) for enum payloads that contain more values of the same type.

## Error families

```pascal fragment=declarations
type InnerError = error
  Empty;
end error;

type InputError = error
  MissingField(Name: string) = 'required field missing';
  InvalidNumber(Line: int64; Cause: InnerError) = 'cannot parse number';
end error;
```

- An error family declares all its variants in one place. It satisfies the `Error` type constraint.
- Each member may declare payload fields and/or an optional message `= '...'`
  (a single nonempty quoted string literal).
- Ordinary payload fields must satisfy `Printable`. A field named `Cause` must
  have an error family type or an `Error`-constrained type parameter.
- Error families support exhaustive `case` and `is` matching.
  For a generic error family, put each `where` clause before the first variant.

```pascal fragment=declarations
type WrapError of [E] = error
  where E: Error;

  Wrapped(Cause: E);
end error;
```

The [payload enum example](../../../../tests/fpas/compiler/payload_enum_values.fpas) constructs variants. See [types](README.md) for generic declarations.

## Read a payload

Only the occupied variant carries a name. Each arm handles one possible state.

```pascal run
program Seats;

uses Std.Console as Console;

type Seat = enum
  Free;
  Taken(Name: string);
end enum;

begin
  const Place: Seat := Seat.Taken('Ada');
  case Place of
    when Seat.Free:
      Console.WriteLn('free');
    when Seat.Taken(const Name: string):
      Console.WriteLn(Name);
  end case;
end program;

```

```text stdout
Ada
```

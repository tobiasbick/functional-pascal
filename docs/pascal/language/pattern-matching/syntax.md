# Pattern matching syntax

## `case` statements and expressions

`case` evaluates the scrutinee once and runs the first arm whose label matches
and whose optional guard evaluates to `true`:

```pascal fragment=packet
  case PacketValue of
    when Packet.Empty:
      Console.WriteLn('empty');
    when Packet.Data(Count := const N: int64, Text := const Msg: string) if N > 0:
      Console.WriteLn(Msg);
    when Packet.Data(_, _):
      null;
  end case;
```

The [pattern example](../../../../tests/fpas/parser/patterns.fpas) uses a range, a payload wildcard and a constant expression.
See [exhaustiveness](exhaustiveness.md) for coverage rules.

In expression position, each arm provides a single expression ending with `;`:

```pascal fragment=case-code
  const Label: string := case Code of
    when 0: 'zero';
    when 1..9: 'digit';
    when const N: int64 if N < 0: 'negative';
    else 'large';
  end case;
```

- Comma-separated labels share an arm (`when 1, 2, 3:`). When alternatives bind
  variables, all alternatives in the arm must bind the same names and types.
- A whole-value binding must be the arm's only label and must have a guard.
- Each `case` needs at least one `when` arm. The optional `else` arm comes last.
- Each arm introduces its own lexical scope. In a statement arm, use `null;` to do nothing.

## Pattern forms

| Form | Meaning |
| --- | --- |
| `const Name: Type` | Binds the matched value. The written type must match the value type. |
| `_` | Ignores a payload in a `case` label or matches an `is` subject |
| `1`, `-5`, `$FF`, `'ok'`, `true`, `false` | Literal equality (supports all integer widths including `uint64`, `int128`, `uint128`) |
| `Low..High` | Inclusive `case` range with constant endpoints for integers, subranges, characters, strings and fieldless enums |
| `ConstName` | Matches a named compile-time `const` (checked at compile time) |
| `(Expr)` | Parenthesized compile-time constant expression (`+`, `-`, `*`, `div`, `mod`, `shl`, `shr`) |
| `DistinctType(Constant)` | Matches a distinct integer, string or boolean value |
| `Some(P)`, `Ok(P)`, `Error(P)` | Matches one positional payload pattern `P` in an `option` or `result` |
| `None` | Matches an absent `option` value |
| `Enum.Variant` / `Enum.Variant(P1, P2)` | Matches enum or error family variants in declaration order. Use either positional or fully named fields. |

Patterns can nest, as in `when Ok(Some(const X: int64)):`.
Use ranges only as whole `case` labels. You can also use distinct integer or string endpoints, as in `when Id(1)..Id(3):`.

## `is` pattern test

`Value is Pattern` evaluates to `boolean` without introducing bindings:

```pascal fragment=response
  if Response is Ok(Some(_)) then
    Console.WriteLn('present');
  end if;
```

## Match a guarded value

The second arm handles present values that fail the guard.

```pascal run
program Shipping;

uses Std.Console as Console;

begin
  const Weight: option of [int64] := Some(2);
  const Label: string := case Weight of
    when Some(const Kg: int64) if Kg > 5: 'heavy';
    when Some(_): 'standard';
    when None: 'unknown';
  end case;
  Console.WriteLn(Label);
end program;

```

```text stdout
standard
```

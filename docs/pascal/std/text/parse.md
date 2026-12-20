# Std.Text.Parse

Use `Std.Text.Parse` to read scalar values from a complete string. Import it
with `uses Std.Text.Parse as Parse;`. The routines return `result`, so callers
can handle malformed values and overflow.

| Routine | Accepted input |
| --- | --- |
| `Boolean(Text)` | The exact spelling `true` or `false` |
| `Int8`, `Int16`, `Int32`, `Int64`, `Int128` | Signed digits with an optional leading `+` or `-` |
| `UInt8`, `UInt16`, `UInt32`, `UInt64`, `UInt128` | Unsigned digits with an optional leading `+` |
| `Float16`, `Float32`, `Float64`, `Float128`, `Decimal` | Decimal digits, an optional leading sign, a decimal point, and an optional exponent |

Pass a [`Format.Radix`](format.md#integers) to each integer routine. Use letters
`A` through `F` in either case for hexadecimal. Supply digits without a radix
prefix or separator. Leading zeros are accepted.

Real parsing accepts `12`, `.5`, `12.`, and `-1.25e+2`. Supply at least one
coefficient digit and a digit after any exponent marker and sign.
The output rounds directly to the target type, with ties to even.
It preserves signed zero and accepts representable subnormal results.

Use [`Trim`](strings.md#trim-and-transform) first if the caller accepts outer
whitespace. Parsing uses ASCII digits and a period. Interpret local number
formats at the application boundary.

| Error | Meaning |
| --- | --- |
| `Invalid(Offset, Message)` | Malformed input at a zero-based UTF-8 byte offset |
| `Range` | A value overflows the target, or a real nonzero value rounds to zero |
| `Limit` | A real coefficient contains more than 20,000 digits |

## Example

```pascal run
program ParseDemo;

uses Std.Console as Console;
uses Std.Text.Format as Format;
uses Std.Text.Parse as Parse;

begin
  const Value: int32 := Parse.Int32('7f', Format.Radix.Hexadecimal).Unwrap();
  Console.WriteLn(Format.Int32(Value, Format.Radix.Decimal));
end;

end program;

```

```text stdout
127
```

## Source

[Public API](../../../../src/fpas/std/text/parse.fpas) ·
[Input scanner](../../../../src/fpas/std/text/parse/input.fpas) ·
[Exact magnitudes](../../../../src/fpas/std/text/parse/magnitude.fpas) ·
[Real conversion](../../../../src/fpas/std/text/parse/real.fpas) ·
[Tests](../../../../tests/fpas/std/text/parse.fpas)

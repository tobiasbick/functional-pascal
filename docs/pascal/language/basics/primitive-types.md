# Primitive types and conversions

## Scalar types

| Family | Types | Domain |
| --- | --- | --- |
| Signed integers | `int8`, `int16`, `int32`, `int64`, `int128` | $-2^{N-1}$ through $2^{N-1}-1$ |
| Unsigned integers | `uint8`, `uint16`, `uint32`, `uint64`, `uint128` | $0$ through $2^N-1$ |
| Binary floats | `float16`, `float32`, `float64`, `float128` | Finite IEEE 754 binary values (including subnormals and signed zero) |
| Decimal | `decimal` | Finite IEEE 754 decimal128 (34 significant digits) |
| Boolean | `boolean` | `true` and `false` |
| Character | `char` | One Unicode scalar, including `#0` |
| String | `string` | Immutable UTF-8 text indexed by Unicode scalar |

Floating-point types and `decimal` contain finite values only; infinities and
NaN are not values in FPAS and fail at runtime (`FP5101`).

A `char` supports equality and ordering by Unicode code point.

## Literal typing

Integer and fractional literals describe exact mathematical values. A compatible
expected type from an annotation, assignment, argument, return value, collection
element, or typed binary operand resolves the literal's type:

- Whole-number spellings (`42`, `1_000`, `$FF`) fit any numeric type whose range
  contains the value.
- Fractional spellings (`1.5`, `2.0e-3`) fit any binary floating-point type or
  `decimal`. Digits are required on both sides of `.`.
- Direct unary minus on an integer literal is included in the range check, so
  `const Low: int8 := -128;` is valid.
- Parentheses preserve expected type context.
- A typed right operand can determine the type of a literal on the left.
  If `Limit` has type `uint64`, then `18446744073709551615 = Limit` compares two `uint64` values.
- In a membership test, a numeric literal takes the array element type or the dictionary key type.
- Without an expected type, whole-number expressions default to `int64` and
  expressions containing a fractional literal default to `float64`.

A text literal with expected type `char` must contain exactly one Unicode
scalar. Without that context, a text literal has type `string`.

```pascal fragment=declarations
const Letter: char := 'é';
const Face: char := #128512;
```

Range and rounding rules:

- Integer literals must fit their resolved integer or subrange bounds.
- Binary float and `decimal` literals round directly to the target format using
  round-to-nearest ties-to-even (`decimal` never rounds through binary).
- A literal that overflows to infinity or rounds a nonzero value to zero is a
  compile-time error.

## Conversions

Use `cast Value as Target` for a checked conversion, such as `cast 100 as int64`.
Put parentheses around a binary expression to convert its result, as in
`cast (Left + Right) as int64`.

- **Float to integer** requires proof that the value is integral. Both `check` and `build` report `FP3100` if proof fails.
  Choose a rounding policy with [Std.Math](../../std/math.md), for example `cast Math.Floor(X) as int32`.
  The compiler recognizes `Floor`, `Ceiling`, `Truncate`, `Round` and `RoundAwayFromZero` from that unit.
  It also follows earlier immutable bindings in the same unit, integer conversions to floats, signs and parentheses.
  Sums, differences and products preserve this property when both operands are integral.
  For an `if` or `case` expression, all result branches must be integral.
  Division and arbitrary function calls need an explicit choice.
  Use `Math.ExactInt64(X)` for a `float64` or `Math.ExactUInt128(X)` for a `float128` to reject fractions at runtime.
- **Runtime integer conversions** check the target range. An out-of-range value reports `FP5101` even after rounding.
  A conversion from `decimal` also checks integrality at runtime.
- **To float or `decimal`**: rounds the source value with round-to-nearest
  ties-to-even; overflow to infinity or nonzero rounding to zero fails (`FP5101`).
- **Literal conversions** use the exact mathematical value. `cast 1.0 as int64`
  returns `1`. `cast 0.1 as decimal` returns exact `0.1`. `cast 1.5 as int64`
  fails at compile time.
- **Characters** convert to their code point with `cast Letter as int64` and
  to one-scalar text with `cast Letter as string`. Convert an `int64` code
  point with `cast Code as char`. A value outside `0..1114111` or in the
  surrogate range `55296..57343` fails with `FP5101`.
- **Strings from code points**: `string.FromCodePoint(Code)` (or `string.FromCodePoint(Code := 65)`)
  converts an `int64` Unicode scalar (`0..1114111`, excluding surrogates
  `55296..57343`) to a one-scalar `string`. `string.FromCodePoint` can also be used
  without parentheses as a `function(Code: int64): string` value.
- **UTF-8 bytes**: `Text.ToUtf8Bytes()` returns the UTF-8 encoding of a `string`
  as `array of uint8` (preserving zero bytes).

For `distinct` wrapping/unwrapping and subrange narrowing, see
[domain types](../types/domain-types.md).

The [numeric tests](../../../../tests/fpas/compiler/conformance/language/numerictypes.fpas) check literal bounds and conversions. See [basics](README.md) for operators.

## Convert a character

Convert a scalar to its code point and back. The conversion preserves the character.

```pascal run
program CodePoint;

uses Std.Console as Console;
uses Std.Text.Format as Format;

begin
  const Letter: char := 'A';
  const Code: int64 := cast Letter as int64;
  Console.WriteLn(Format.Int64(Code, Format.Radix.Decimal));
  Console.WriteLn(string.FromCodePoint(Code));
end;

end program;

```

```text stdout
65
A
```

# Std.Text.Format

`Std.Text.Format` converts [primitive numeric values](../../language/basics/primitive-types.md)
to text and inserts values into patterns. Numeric output uses ASCII digits and a period as the decimal separator.

Use [Std.Text.Parse](parse.md) to read numbers back into a typed value.

## Composite formatting

Use [string interpolation](../../language/basics/interpolation.md) for text written in source.
For example, `$'Hello, {Name}!'` inserts the value of `Name`.
Without a code, interpolation uses the [console representation](../console.md#rules) for each `Printable` value.
Use a typed formatter when you need a specific [radix](#integers) or [real style](#real-numbers).

For a pattern from a file or user, import `Std.Text.Format` as `Format`.
Call `Format.TryText(Pattern, Args)` and handle its result. It returns
`Ok(string)` or `Error(FormatError.Invalid(Offset, Message))`. The offset counts
UTF-8 bytes from zero and can point immediately past the last byte for incomplete input.

A field has the form `{index[,width][:code[digits]]}` without spaces.
Indices start at zero. Repeat or reorder them freely. Write `{{` and `}}`
for literal braces. Width pads with spaces on the left, or on the right
for negative widths. It counts Unicode scalars and never truncates a value.

| Pattern | Arguments | Output |
| --- | --- | --- |
| `{1} #{0:D3}` | `[7, 'Ada']` | `Ada #007` |
| `Price: {0:F2} EUR` | `[12.5]` | `Price: 12.50 EUR` |
| `Color: #{0:X6}` | `[255]` | `Color: #0000FF` |
| `{{{0,-4}}}` | `['é']` | `{é   }` |

`TryText` takes an `array of Format.Argument`. In a literal of this type,
the compiler packs each [`Printable` value](../../language/types/generics.md#type-constraints) automatically.
It preserves existing `Format.Argument` values. To use an array as one field, pass `[Items]`.

- Strings and characters appear verbatim. Booleans print as `true` or `false`.
  These values accept no format code.
- Integers default to decimal. Use `D` for decimal, `B` for binary, `O` for
  octal and `X` or `x` for uppercase or lowercase hexadecimal. Digits specify
  the minimum digit count. Zero padding follows the minus sign.
- In runtime patterns, [complex values](../math/complex.md#formatting-and-examples) use real formatting on each component and align as one field.
- Real numbers in runtime patterns default to `RoundTrip`. Use `F` for fixed or `E` for scientific
  notation. Digits specify decimal places and default to two.
- The compiler converts other `Printable` arguments to console text. These arguments accept alignment only.

Codes also accept lowercase letters. Width magnitude and digits are limited
to 20000. Missing arguments, malformed fields and incompatible codes fail.

Run [messages](../../../../examples/std/text/format/messages.fpas) and
[error handling](../../../../examples/std/text/format/validation.fpas).
The [formatting tests](../../../../tests/fpas/std/text/format.fpas) cover interpolation and runtime patterns.

## Integers

| Routines | Input types |
| --- | --- |
| `Int8`, `Int16`, `Int32`, `Int64`, `Int128` | Signed integers |
| `UInt8`, `UInt16`, `UInt32`, `UInt64`, `UInt128` | Unsigned integers |

Each routine takes a value and a `Radix` of `Binary`, `Octal`, `Decimal`, or
`Hexadecimal`. The output has no radix prefix or leading zeros. Hexadecimal
digits use lowercase letters. A negative value has a leading minus.

## Real numbers

`Float16`, `Float32`, `Float64`, `Float128`, and `Decimal` each take a value
and a `RealStyle`.

| Style | Output |
| --- | --- |
| `RoundTrip` | Text that reads back to the same value in the source type |
| `Fixed(Places)` | Fixed notation with exactly `Places` digits after the decimal point |
| `Scientific(Places)` | One digit before the decimal point, `Places` digits after it, and an exponent with an explicit sign |

`Fixed(0)` and `Scientific(0)` omit the decimal point. Use `RoundTrip`
to produce a valid FPAS spelling for any real value.

For binary values, `RoundTrip` uses the fewest significant digits that round
back to the source value. For `decimal`, it preserves all significant digits.
It chooses fixed or scientific notation based on the decimal exponent.

`Fixed` and `Scientific` round the exact value to the nearest output value.
If the value is halfway between two outputs, they choose the even last digit.
All styles preserve a negative sign on zero. `Precision` accepts 0 through
20,000 places.

The real formatters use the platform math library to read the sign of zero.
Call them outside `parallel` initializers.

## Verification

The [numeric format tests](../../../../tests/native/numerics/numberformat.fpas)
check the integer widths, radix, rounding, and signed zero. They compile
`RoundTrip` output as FPAS literals and compare the results with the input values.

## Source

| File | Responsibility |
| --- | --- |
| [format.fpas](../../../../src/fpas/std/text/format.fpas) | Public types and formatter entry points |
| [integers.fpas](../../../../src/fpas/std/text/format/integers.fpas) | Format signed and unsigned integers |
| [real.fpas](../../../../src/fpas/std/text/format/real.fpas) | Round coefficients and write fixed or scientific notation |
| [scale.fpas](../../../../src/fpas/std/text/format/scale.fpas) | Convert binary and decimal values to exact decimal coefficients |

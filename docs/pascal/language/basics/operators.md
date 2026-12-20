# Operators and evaluation order

## Precedence (highest to lowest)

| Level | Operators | Associativity / form |
| ---: | --- | --- |
| 1 | `()`, `[]`, `.`, `with ... end with` | Left-to-right postfix |
| 2 | unary `-`, `try`, `cast … as …` | Prefix |
| 3 | `*`, `/`, `div`, `mod`, `shl`, `shr` | Left-to-right multiplicative |
| 4 | `+`, `-` | Left-to-right additive |
| 5 | `=`, `<>`, `<`, `>`, `<=`, `>=`, `in`, `is` | Non-associative |
| 6 | `not` | Prefix |
| 7 | `and`, `or`, `xor` | Same-operator chain (parenthesize to mix) |

## Arithmetic and concatenation

| Operator | Operand types | Result |
| --- | --- | --- |
| `+` | Same numeric type, `string` or [dynamic arrays](../types/arrays.md) of the same element type | Same type |
| binary `-`, `*` | Same numeric type | Same type |
| unary `-` | Signed integer, binary float, or `decimal` | Same type |
| `div`, `mod` | Same integer type | Same integer type |
| `shl`, `shr` | Same integer type | Same integer type |
| `/` | Same binary float type or `decimal` | Same type |
| `+`, `-`, unary `-`, `*`, `/` | [Std.Math.Complex.Value](../../std/math/complex.md) | Same type |

- Operands with different fixed numeric types require explicit conversion.
- Arithmetic on two values of the same [distinct numeric type](../types/distinct-types.md) returns that type.
- Integer `div` truncates toward zero; `mod` keeps the dividend's sign unless
  the remainder is zero. Division/modulo by zero and signed minimum divided by
  `-1` fail at runtime (`FP5101`); signed minimum `mod -1` equals `0`.
- Integer overflow on `+`, `-`, `*`, or unary `-` fails at runtime (`FP5101`).
  Use [Std.Math.Integer](../../std/math/integer.md#explicit-overflow-handling)
  to wrap or return `None` for addition, subtraction and multiplication.
- `shl` moves bits toward the high end. `shr` moves bits toward bit 0 and
  fills the high end with zeros for every integer type.
- The same shift rules apply to constant expressions. In an `int8` pattern, `(-1 shr 1)` matches `127`.
- Bits that move past the width are discarded.
- A shift count below 0 or greater than or equal to the width fails.
  A constant count outside that range is a compile-time error.
  A variable count fails at runtime (`FP5101`).
- Floating-point and `decimal` operations round after each operation
  (round-to-nearest ties-to-even). Division by `0.0` or `-0.0` and overflow to
  infinity fail at runtime (`FP5101`).

## Comparisons, `in`, and `is`

- `=` and `<>` compare two operands of the same `Equatable` type (`-0.0 = 0.0`
  is `true`).
- `<`, `>`, `<=`, `>=` require `Comparable` operands.
  These include numbers, `char`, `string`, fieldless enums, subranges and distinct types based on numbers or strings.
- `Candidate in Container` tests array element membership (`T in array of T`),
  dictionary key membership (`K in dict of K to V`), or substring membership
  (`string in string`). Array elements and dictionary keys must satisfy `Equatable`.
- `Value is Pattern` tests a nonbinding pattern and returns `boolean`. See
  [pattern syntax](../pattern-matching/syntax.md).

## Bitwise operators

- `not`, `and`, `or`, and `xor` accept two forms. Boolean operands follow
  [Logical operators](#logical-operators). Integer operands use one integer
  type and produce that type.
- Integer `not` complements every bit. `not cast 0 as uint8` is `255`.
  `not cast 0 as int8` is `-1`.
- `=` binds tighter than `not`. Write `(not Value) = Mask`.
- Integer `and`, `or`, and `xor` combine bits and evaluate both operands.
- A boolean mixed with an integer is a type error.
- A subrange widens to `int64` before a bitwise operator, as it does for
  arithmetic.

## Bits and slices

- `Value[Index]` reads one bit as `boolean`. Bit 0 is the least significant
  bit. `if Value[2] then` tests that bit.
- `Value[Low..High]` reads an inclusive slice. The result has the same integer
  type, with the selected bits aligned at bit 0 and the other bits clear.
- `(cast -1 as int8)[0..7]` is `-1`. `(cast -1 as int8)[0..6]` is `127`.
- The index uses the value's storage integer type. An integer literal takes
  that type. `Value[Index]` accepts an expression.
- A subrange widens to `int64` before a bit read. A slice of a subrange has
  type `int64`.
- A `distinct` integer keeps that type. Its index uses the underlying integer.
- `Value[Index] := Flag` writes a `boolean`.
  `Value[Low..High] := Part` writes an integer of the slice type.
- The written slice must fit in the selected width. A negative value fits only
  when the slice covers every bit of the type.
- The compiler rejects out-of-range constant indices, empty constant ranges,
  and oversized constants for a fixed slice. Violations that depend on
  runtime values fail with `FP5101`.
- Assignment reads the integer, updates the selected bits, and writes the
  whole integer. `Item[2..4][0] := true` updates the slice, then the outer
  integer.

The [bit operations fixture](../../../../tests/fpas/compiler/bits.fpas) checks valid reads, writes, and shifts.
Runtime tests cover an [out-of-range index](../../../../tests/fpas/runtime/bit-index.fpas),
an [oversized slice value](../../../../tests/fpas/runtime/bit-slice.fpas), a
[negative shift count](../../../../tests/fpas/runtime/bit-negative-shift.fpas), and a
[shift by the operand width](../../../../tests/fpas/runtime/bit-shift.fpas).

## Logical operators

- Boolean `not`, `and`, `or`, and `xor` require `boolean` operands.
- Mixing `and`, `or`, and `xor` in one chain without parentheses is a syntax
  error. Write `(A and B) or C`. The same rule applies to integer chains.
- Boolean `and` stops at the first `false`. Boolean `or` stops at the first
  `true`. Boolean `xor` evaluates both operands. A skipped operand performs no
  effects and raises no runtime failure.

## Evaluation order

- Postfix chains evaluate left to right from base through each suffix.
- Binary operands, call arguments (including reordered named arguments), and
  collection literal elements evaluate left to right in written order.
- Record constructions evaluate explicitly supplied fields in written order,
  then omitted defaulted fields in declaration order.
- Statements run in source order.

The [evaluation-order example](../../../../tests/fpas/runtime/evaluation-order.fpas) exercises calls and record construction. See [basics](README.md) for literal types.

## Split a duration

Use integer division for whole minutes and the remainder for seconds.

```pascal run
program Duration;

uses Std.Console as Console;
uses Std.Text.Format as Format;

begin
  const Seconds: int64 := 125;
  Console.WriteLn(Format.Int64(Seconds div 60, Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(Seconds mod 60, Format.Radix.Decimal));
end;

end program;

```

```text stdout
2
5
```

# Std.Math.BigInteger

Use `Std.Math.BigInteger` for exact arbitrary-precision signed integer arithmetic.
Import the unit with `uses Std.Math.BigInteger as BigInt;`.
Use [`Std.Math.Integer`](integer.md) for fixed-width machine integers.

```pascal run
program BigIntegerDemo;

uses Std.Console as Console;
uses Std.Math.BigInteger as BigInt;

begin
  const A: BigInt.BigInt := BigInt.BigInt.Parse('100000000000000000000000000000000').Unwrap();
  const B: BigInt.BigInt := BigInt.BigInt.FromInt64(-7);
  const Parts: BigInt.DivRemResult := A.DivRem(B).Unwrap();
  const Text: string := Parts.Quotient.ToDecimal().Unwrap();
  const RemText: string := Parts.Remainder.ToDecimal().Unwrap();
  Console.WriteLn($'q={Text} r={RemText}');
end;

end program;

```

```text stdout
q=-14285714285714285714285714285714 r=2
```

## Representation and invariants

- `BigInt` stores a sign flag and private little-endian 32-bit magnitude words (`Base = 2^32`).
- Every valid value removes high zero words. Zero has an empty word array and a cleared sign.
- The default value `BigInt()` equals canonical zero.
- Multiplication and carry loops use `uint64` intermediates.
- Because `(2^32 - 1)^2 + 2*(2^32 - 1) = 2^64 - 1`, `a * b + carry + acc` fits in `uint64` without overflow.
- Division truncates toward zero. For dividend `a` and nonzero divisor `b`, `a = q * b + r`, `|r| < |b|`, and any nonzero `r` has the sign of `a`.
- `Gcd` uses Lehmer's algorithm with `DivRem` fallback and always returns a non-negative value. `Gcd(0, 0)` returns `0`.

## Limits and errors

Every budgeted operation accepts a `Limits` record.

| Field | Default | Meaning |
| --- | --- | --- |
| `MaxWords` | `65536` | Maximum 32-bit magnitude words in a result |
| `MaxDecimalDigits` | `1000000` | Maximum ASCII decimal digits parsed or formatted |
| `MaxScratchWords` | `131072` | Maximum 32-bit words in temporary working buffers |

Operations validate all limits and check count arithmetic before allocation.
A zero divisor fails with `DivisionByZero` before any scratch allocation.

| `BigIntError` variant | Meaning |
| --- | --- |
| `InvalidLimit` | One or more `Limits` fields were negative |
| `DivisionByZero` | Division or remainder received a zero divisor |
| `InvalidSyntax(ByteOffset)` | Decimal text violated syntax rules at the zero-based UTF-8 byte offset |
| `OutOfRange` | Value did not fit in the target machine integer type |
| `LimitExceeded` | Word, digit, or scratch budget was exceeded |

## Operations

| Category | Routines |
| --- | --- |
| Constants | `BigInt.Zero()`, `BigInt.One()`, `BigInt.MinusOne()` |
| Signed constructors | `FromInt8`, `FromInt16`, `FromInt32`, `FromInt64`, `FromInt128` |
| Unsigned constructors | `FromUInt8`, `FromUInt16`, `FromUInt32`, `FromUInt64`, `FromUInt128` |
| Decimal I/O | `Parse`, `ParseWithLimits`, `ToDecimal`, `ToDecimalWithLimits` |
| Narrowing | `ToInt8`, `ToInt16`, `ToInt32`, `ToInt64`, `ToInt128`, `ToUInt8`, `ToUInt16`, `ToUInt32`, `ToUInt64`, `ToUInt128` |
| Queries | `IsZero`, `IsNegative`, `IsPositive`, `Sign`, `WordLength`, `BitLength`, `Compare`, `Equals`, `Min`, `Max` |
| Arithmetic | `Negate`, `Abs`, `Add`, `AddWithLimits`, `Subtract`, `SubtractWithLimits`, `Multiply`, `MultiplyWithLimits` |
| Division and GCD | `DivRem`, `DivRemWithLimits`, `Divide`, `DivideWithLimits`, `Remainder`, `RemainderWithLimits`, `Gcd`, `GcdWithLimits` |

`ToDecimal` and `ToDecimalWithLimits` are pure. They format a local copy of the magnitude and preserve the input integer.

Signed constructors invert bits before adding `1` in the unsigned target width, so minimum signed values never overflow.
`Parse` accepts an optional leading `-` followed by one or more ASCII digits `'0'..'9'`. It rejects `+`, whitespace, and separators.
Leading zeros and `-0` normalize to canonical zero.

## Source

- [BigInteger](../../../../src/fpas/std/math/biginteger.fpas)
- [Limits](../../../../src/fpas/std/math/biginteger/limits.fpas)
- [Magnitude](../../../../src/fpas/std/math/biginteger/magnitude.fpas)
- [Decimal](../../../../src/fpas/std/math/biginteger/decimal.fpas)
- [Unit tests](../../../../tests/fpas/std/math/biginteger.fpas)
- [Native tests](../../../../tests/native/numerics/bigarithmetic.fpas)

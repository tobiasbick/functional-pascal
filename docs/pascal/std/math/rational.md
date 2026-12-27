# Std.Math.Rational

Import `Std.Math.Rational` as `Rational`.
The unit provides exact signed rational numbers stored in canonical reduced form.
Use [`Std.Math.Integer`](integer.md) for integer divisibility and [`Std.Math`](../math.md) for `float64` calculations.

```pascal run
program RationalDemo;

uses Std.Console as Console;
uses Std.Math.Rational as Rational;

begin
  const Ratio: Rational.Fraction := Rational.Fraction.Create(6, -9).Unwrap();
  const Half: Rational.Fraction := Rational.Fraction.Create(1, 2).Unwrap();
  const Sum: Rational.Fraction := Ratio.Add(Half).Unwrap();
  const KmhToMs: Rational.Fraction := Rational.Fraction.Create(5, 18).Unwrap();
  const MsToKmh: Rational.Fraction := Rational.Fraction.Create(18, 5).Unwrap();
  const Product: Rational.Fraction := KmhToMs.Multiply(MsToKmh).Unwrap();

  const ZeroDiv: boolean := case Half.Divide(Rational.Fraction.Zero()) of
    when Ok(_): false;
    when Error(const Cause: Rational.RationalError): Cause is
      Rational.RationalError.ZeroDenominator;
  end case;

  const MinInt64: int64 := -9223372036854775807 - 1;
  const NegOverflow: boolean := case Rational.Fraction.FromInt(MinInt64).Negate() of
    when Ok(_): false;
    when Error(const Cause: Rational.RationalError): Cause is Rational.RationalError.Overflow;
  end case;

  Console.WriteLn($"reduced={Ratio.Numerator()}/{Ratio.Denominator()}");
  Console.WriteLn($"sum={Sum.Numerator()}/{Sum.Denominator()} float={Sum.ToFloat64():F4}");
  Console.WriteLn($"roundtrip={Product.Numerator()}/{Product.Denominator()}");
  Console.WriteLn($"zero_div={ZeroDiv} min_int64_overflow={NegOverflow}");
end;

end program;

```

```text stdout
reduced=-2/3
sum=-1/6 float=-0.1667
roundtrip=1/1
zero_div=true min_int64_overflow=true
```

## Storage and overflow rules

- `Fraction` stores `Numerator` and `Denominator` as `int64` values in canonical reduced form.
- Every valid `Fraction` has a positive denominator (`Denominator() > 0`) and coprime terms (`Gcd(|Numerator|, Denominator) = 1`).
- Zero always normalizes to `0 / 1`.
- Construction and arithmetic use `int128` intermediates and reduce by greatest common divisor before range checks.
- Cross-cancellation runs before multiplication and division so reducible intermediate products avoid overflow.
- `MinInt64` (`-9223372036854775808`) has no positive `int64` negation. Negating `MinInt64`, calling `Abs` on it, or moving `MinInt64` into the denominator returns `RationalError.Overflow` unless common factors reduce the result into the `int64` range.
- `ToFloat64` casts both terms to `float128` before division to avoid double-rounding above `2^53`.

## Operations

| Routine | Behavior |
| --- | --- |
| `Fraction.Zero()`, `Fraction.One()` | Return `0 / 1` or `1 / 1` |
| `Fraction.FromInt(Value)` | Return exact integer fraction `Value / 1` |
| `Fraction.Create(Numerator, Denominator)` | Normalize and reduce `Numerator / Denominator`, returning `result of (Fraction, RationalError)` |
| `F.Numerator()`, `F.Denominator()` | Return the signed reduced numerator or positive denominator |
| `F.IsZero()`, `F.IsInteger()`, `F.Sign()` | Test zero, test `Denominator() = 1`, or return `-1`, `0`, or `1` |
| `F.Negate()`, `F.Abs()`, `F.Reciprocal()` | Return `-F`, `|F|`, or `1 / F` with checked range and zero validation |
| `F.Add(Other)`, `F.Subtract(Other)` | Return exact sum or difference using `int128` intermediates |
| `F.Multiply(Other)`, `F.Divide(Other)` | Return exact product or quotient with pre-cancellation |
| `F.Compare(Other)`, `F.Equals(Other)` | Compare exactly with `int128` cross-products or compare canonical terms |
| `F.Min(Other)`, `F.Max(Other)` | Return the smaller or greater rational value |
| `F.ToFloat64()` | Convert `F` to `float64` with `float128` division |

## Errors

| `RationalError` variant | Meaning |
| --- | --- |
| `ZeroDenominator` | Denominator or divisor was zero |
| `Overflow` | Reduced numerator or denominator fell outside the signed 64-bit integer range |

## Source

- [Rational](../../../../src/fpas/std/math/rational.fpas)
- [Unit tests](../../../../tests/fpas/std/math/rational.fpas)
- [Native tests](../../../../tests/native/numerics/phase5.fpas)
- [Example](../../../../examples/std/math/numerics.fpas)
- [Benchmark](../../../../benchmarks/std/math/numerics.fpas)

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

  Console.WriteLn($'reduced={Ratio.Numerator()}/{Ratio.Denominator()}');
  Console.WriteLn($'sum={Sum.Numerator()}/{Sum.Denominator()} float={Sum.ToFloat64():F4}');
  Console.WriteLn($'roundtrip={Product.Numerator()}/{Product.Denominator()}');
  Console.WriteLn($'zero_div={ZeroDiv} min_int64_overflow={NegOverflow}');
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

## Arbitrary-precision fractions

`BigFraction` provides exact signed rational numbers backed by [`Std.Math.BigInteger`](biginteger.md).
Use `BigFraction` when numerators or denominators exceed `int64` or when intermediate operations must never overflow a fixed width.
Bounded callers that import only `Fraction` avoid dragging `BigFraction` and `BigInteger` into the linked executable.

```pascal run
program BigFractionDemo;

uses Std.Console as Console;
uses Std.Math.BigInteger as Big;
uses Std.Math.Rational as Rational;

begin
  const Left: Rational.BigFraction := Rational.BigFraction.Parse('1/12').Unwrap();
  const Right: Rational.BigFraction := Rational.BigFraction.Parse('1/18').Unwrap();
  const Sum: Rational.BigFraction := Left.Add(Right).Unwrap();

  const Scale: Big.BigInt := Big.BigInt.Parse('1000000000000000000000000000000').Unwrap();
  const BigRatio: Rational.BigFraction := Rational.BigFraction.Create(
    Scale.Multiply(Big.BigInt.FromInt64(3)).Unwrap(),
    Scale.Multiply(Big.BigInt.FromInt64(-7)).Unwrap()
  ).Unwrap();
  const Narrowed: Rational.Fraction := BigRatio.ToFraction().Unwrap();

  const MinInt64: int64 := -9223372036854775807 - 1;
  const NegMin: Rational.BigFraction := Rational.BigFraction.FromInt64(MinInt64).Negate();
  const TooLarge: boolean := case NegMin.ToFraction() of
    when Ok(_): false;
    when Error(const Cause: Rational.BigRationalError): Cause is
      Rational.BigRationalError.OutOfRange;
  end case;

  Console.WriteLn($'sum={Sum.ToCanonicalString().Unwrap()}');
  Console.WriteLn($'reduced={BigRatio.ToCanonicalString().Unwrap()}');
  Console.WriteLn($'narrowed={Narrowed.Numerator()}/{Narrowed.Denominator()}');
  Console.WriteLn($'neg_min={NegMin.ToCanonicalString().Unwrap()} out_of_range={TooLarge}');
end;

end program;

```

```text stdout
sum=5/36
reduced=-3/7
narrowed=-3/7
neg_min=9223372036854775808/1 out_of_range=true
```

### Canonical form, parsing, and limits

- Every `BigFraction` stores private reduced `BigInt` terms with a positive denominator (`Denominator().IsPositive()`).
- Zero normalizes to `0/1`. The default value `BigFraction()` equals `0/1`.
- `AddWithLimits` uses Knuth's §4.5.1 formula (`g = gcd(d1, d2)`, `t = n1*(d2/g) + n2*(d1/g)`, `g2 = gcd(|t|, g)`) to reduce denominator growth.
- `MultiplyWithLimits` and `DivideWithLimits` cancel cross-term greatest common divisors before multiplying.
- `Negate` and `Abs` preserve canonical form and cannot overflow.
- `ToFraction` narrows only after reduction. It returns `BigRationalError.OutOfRange` when either term exceeds `int64`.
- `ParseWithLimits` accepts canonical `<num>/<den>` text separated by one ASCII `/`. It rejects missing or extra slashes, empty terms, `+`, whitespace, and separators, and reports the zero-based UTF-8 `ByteOffset` of the first invalid byte. It checks `MaxDecimalDigits` against the combined numerator and denominator digit counts.
- `BigFraction.ToCanonicalString` and `BigFraction.ToCanonicalStringWithLimits` are pure.
- `ToCanonicalStringWithLimits` always writes `<num>/<den>` (for example `0/1`, `-2/3`, `5/1`). It checks `MaxDecimalDigits` against the numerator digits plus `/` plus the denominator digits before allocating the output string.
- Resource limits use `Std.Math.BigInteger.Limits`. Failed operations leave both operands unchanged.

### BigFraction operations

| Routine | Behavior |
| --- | --- |
| `BigFraction.Zero()`, `BigFraction.One()` | Return `0/1` or `1/1` |
| `BigFraction.FromBigInt(Value)`, `BigFraction.FromInt64(Value)` | Return exact integer fraction `Value/1` |
| `BigFraction.FromFraction(Value)` | Widen a bounded `Fraction` exactly |
| `BigFraction.Create(Numerator, Denominator)`, `CreateWithLimits(..., Budget)` | Normalize and reduce `Numerator/Denominator` |
| `BigFraction.Parse(Text)`, `ParseWithLimits(Text, Budget)` | Parse strict canonical `<num>/<den>` text |
| `F.Numerator()`, `F.Denominator()` | Return the signed reduced numerator or positive denominator |
| `F.IsZero()`, `F.IsInteger()`, `F.Sign()` | Test zero, test `Denominator() = 1`, or return `-1`, `0`, or `1` |
| `F.ToFraction()` | Narrow reduced terms to bounded `Fraction`, or return `OutOfRange` |
| `F.ToCanonicalString()`, `ToCanonicalStringWithLimits(Budget)` | Format always as `<num>/<den>` |
| `F.Negate()`, `F.Abs()`, `F.Reciprocal()` | Return `-F`, `|F|`, or `1/F` (`ZeroDenominator` when zero) |
| `F.Add(Other)`, `AddWithLimits(Other, Budget)` | Exact sum with Knuth §4.5.1 denominator reduction |
| `F.Subtract(Other)`, `SubtractWithLimits(Other, Budget)` | Exact difference via negated right operand |
| `F.Multiply(Other)`, `MultiplyWithLimits(Other, Budget)` | Exact product with cross-cancellation |
| `F.Divide(Other)`, `DivideWithLimits(Other, Budget)` | Exact quotient with cross-cancellation (`ZeroDenominator` when divisor is zero) |
| `F.Compare(Other)`, `CompareWithLimits(Other, Budget)` | Exact comparison returning `-1`, `0`, or `1` |
| `F.Equals(Other)` | Canonical component equality with no allocations |
| `F.Min(Other)`, `MinWithLimits`, `F.Max(Other)`, `MaxWithLimits` | Return the smaller or greater rational value |

### BigRationalError variants

| `BigRationalError` variant | Meaning |
| --- | --- |
| `ZeroDenominator` | Denominator or divisor was zero |
| `OutOfRange` | Reduced numerator or denominator fell outside the destination range |
| `InvalidSyntax(ByteOffset)` | Text violated canonical `<num>/<den>` syntax at the zero-based UTF-8 byte offset |
| `InvalidLimit` | One or more fields in `BigInteger.Limits` were negative |
| `LimitExceeded` | Operation exceeded the configured word, digit, or scratch limit |

## Source

- [Rational facade](../../../../src/fpas/std/math/rational.fpas)
- [Bounded Fraction](../../../../src/fpas/std/math/rational/bounded.fpas)
- [BigFraction](../../../../src/fpas/std/math/rational/bigfraction.fpas)
- [Unit tests (bounded)](../../../../tests/fpas/std/math/rational.fpas)
- [Unit tests (BigFraction)](../../../../tests/fpas/std/math/bigfraction.fpas)
- [Native tests](../../../../tests/native/numerics/phase5.fpas)
- [Example](../../../../examples/std/math/numerics.fpas)
- [Benchmark](../../../../benchmarks/std/math/numerics.fpas)

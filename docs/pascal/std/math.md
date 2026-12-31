# Std.Math

Use `Std.Math` for `float64` calculations. Import the unit with
`uses Std.Math as Math;`. Angles are in radians. Use an explicit
[conversion](../language/basics/primitive-types.md#conversions) for other numeric types.

For complex arithmetic, see [Std.Math.Complex](math/complex.md).
For exact integer arithmetic, see [Std.Math.Integer](math/integer.md).
For exact rational fractions, see [Std.Math.Rational](math/rational.md).
For vectors, matrices, and quaternions, see [Std.Math.Linear](math/linear.md).
For runtime-sized dense matrices and direct solvers, see [Std.Math.Linear.Dense](math/linear/dense.md).
For eigenpairs and singular values, see [spectral factorizations](math/linear/spectral.md).
For compressed sparse rows and matrix-vector products, see [Std.Math.Linear.Sparse](math/linear/sparse.md).
For compensated summation, quadrature, roots, and nonlinear solvers, see [Std.Math.Numerics](math/numerics.md).
For splines and Bézier curves, see [Std.Math.Interpolation](math/interpolation.md).
For initial-value ODE solvers, see [Std.Math.DifferentialEquations](math/differentialequations.md).
For descriptive statistics, linear regression, and uncertainty propagation, see [Std.Math.Statistics](math/statistics.md).
For probability distributions and seeded sampling, see [Std.Math.Statistics.Distributions](math/statistics/distributions.md).
For word operations, see [Std.Math.Bits](math/bits.md).
For seeded samples, see [Std.Math.Random](math/random.md).

## Operations

| Task | Routines |
| --- | --- |
| Powers and roots | `Pow(Base, Exponent)`, `Sqrt(Value)`, `Cbrt(Value)` |
| Exponentials | `Exp(Value)`, `Exp2(Value)`, `Expm1(Value)` |
| Logarithms | `Log(Value)` (natural), `Log2(Value)`, `Log10(Value)`, `LogBase(Value, Base)`, `Log1p(Value)` |
| Trigonometry | `Sin(Angle)`, `Cos(Angle)`, `Tan(Angle)`, `Asin(Value)`, `Acos(Value)`, `Atan(Value)`, `Atan2(Y, X)` |
| Geometry | `Hypot(X, Y)`, `Radians(Angle)`, `Degrees(Angle)` |
| Hyperbolic functions | `Sinh(Value)`, `Cosh(Value)`, `Tanh(Value)`, `Asinh(Value)`, `Acosh(Value)`, `Atanh(Value)` |
| Rounding | `Floor(Value)`, `Ceiling(Value)`, `Truncate(Value)`, `Round(Value)`, `RoundAwayFromZero(Value)` |
| Exact integer conversion | `ExactInt64(Value)` takes a `float64`. `ExactUInt128(Value)` takes a `float128`. |
| Floating-point remainders | `Modulo(Value, Divisor)` uses a truncated quotient. `Remainder(Value, Divisor)` uses a quotient rounded to nearest, ties to even. |
| Signs and bounds | `Abs(Value)`, `Sign(Value)`, `SignBit(Value)`, `CopySign(Magnitude, SignSource)`, `Min(Left, Right)`, `Max(Left, Right)`, `Clamp(Value, Low, High)` |
| Interpolation and arithmetic | `Lerp(Start, Finish, Weight)`, `FusedMultiplyAdd(Left, Right, Addend)` |
| Binary representation | `BinaryExponent(Value)`, `Decompose(Value)`, `ScaleByPowerOfTwo(Value, Exponent)`, `NextAfter(Value, Toward)`, `Ulp(Value)`, `IsFinite(Value)`, `IsNormal(Value)`, `IsSubnormal(Value)`, `CanonicalZero(Value)` |
| Special functions | `Erf(Value)`, `Erfc(Value)`, `Gamma(Value)`, `LogGamma(Value)` |

Constants are `Pi`, `Tau`, `E`, `Ln2`, `Ln10`, `Sqrt2`, `MaxFinite`,
`MinNormal`, and `MinPositive`. `MinPositive` is the smallest positive
subnormal value. `MaxFinite` is the largest finite value.

## Input and result rules

- Supply nonnegative input to `Sqrt` and positive input to `Log`,
  `Log2`, `Log10`, and `LogBase`. The base of `LogBase` must be positive
  and differ from one. `Log1p(X)` computes the natural logarithm of `1 + X`
  for `X > -1`. Use it near zero. Use `Expm1(X)` near zero to compute
  `Exp(X) - 1`.
- Supply values in `[-1, 1]` to `Asin` and `Acos`. Supply values in
  `(-1, 1)` to `Atanh` and values at least one to `Acosh`.
  `Gamma` has poles at zero and the negative integers.
  `LogGamma` requires positive input and remains finite past the overflow limit of `Gamma`.
- The rounding routines, including `Floor` and `Round`, return `float64`.
  Use a rounding function before a cast if the compiler cannot prove that the float is integral.
  For example, `cast Math.Floor(X) as int32` rounds down and checks the range at runtime.
  Use `ExactInt64` or `ExactUInt128` to require an exact value at runtime.
  Both functions report `FP5101` for a fraction or a value outside the destination range.
  [Numeric conversions](../language/basics/primitive-types.md#conversions)
- `Round` rounds halfway values to the even integer. `RoundAwayFromZero`
  rounds halfway values to the integer with greater magnitude.
- A divisor for either remainder routine must be nonzero.
- `Clamp` requires `Low <= High`. `Lerp` requires `0 <= Weight <= 1`.
  `Min` and `Max` return the left operand on ties, including signed
  zeroes. `Sign` returns `int64` and both zeroes map to 0.
  `SignBit` distinguishes negative zero from positive zero.
  The [FPASM sign operations](../../../src/fpas/std/math/signs.fpasm) read and copy the sign without converting the magnitude.
- For nonzero `Value`, `BinaryExponent` returns the floor of
  `log2(abs(Value))` as `int32`. `Decompose` returns a `BinaryParts`
  record with `Fraction` and `Exponent`. Scale that fraction by
  `2^Exponent` to reconstruct the value. Nonzero fractions have magnitude
  in `[0.5, 1)`. Zero keeps its sign and uses exponent 0.
  `ScaleByPowerOfTwo` rounds subnormal results to the nearest representable
  value. At a tie it chooses the value with an even low bit.
- `Ulp` gives the distance to the next greater magnitude. At `MaxFinite`
  and its negative, it uses the distance to the lower magnitude.
- `IsFinite` returns `true` for values within `[-MaxFinite, MaxFinite]`.
  `CanonicalZero` maps `-0.0` to `+0.0`.

FPAS real values are finite. A domain error or overflow that makes a C math
routine return NaN or infinity reports `FP5206`. Underflow can yield a signed
zero. See [real types](../language/basics/primitive-types.md#scalar-types) and
[C calls](../language/functions/c-imports.md#runtime-behavior). The numerical
functions backed by C use the system math library on Linux and Windows.
Results of approximations can differ in their last bits between systems.
C-backed calls are subject to the [contract rules](../language/functions/contracts.md).

## Parallel calculation

All scalar `Std.Math` operations can run in a `parallel` initializer or an `array.GenerateParallel` callback.
The same input and result checks apply on workers. For example, `Sqrt(-1.0)` reports `FP5206` and cancels sibling work.
Combine [index-ordered results](../language/concurrency/parallel.md#data-parallel-arrays) in a fixed order when rounding matters.

The [parallel math tests](../../../tests/fpas/runtime/parallel-math.fpas) compare both parallel forms with serial results.

## Example

Compute a vector length and the base-two logarithm of a power of two.

```pascal run
program MathDemo;

uses Std.Console as Console;
uses Std.Math as Math;
uses Std.Text.Format as Format;

begin
  Console.WriteLn(Format.Int64(Math.ExactInt64(Math.Hypot(3.0, 4.0)), Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(Math.ExactInt64(Math.Log2(8.0)), Format.Radix.Decimal));
end;

end program;

```

```text stdout
5
3
```

[Source](../../../src/fpas/std/math.fpas) ·
[Tests](../../../tests/fpas/std/math/real.fpas) ·
[Standard library](README.md)

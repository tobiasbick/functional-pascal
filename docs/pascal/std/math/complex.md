# Std.Math.Complex

Import `Std.Math.Complex` as `C`. A `C.Value` stores two finite `float64`
components, `Real` and `Imaginary`. The imaginary unit is `C.Create(0.0, 1.0)`.

```pascal run
program ComplexDemo;

uses Std.Console as Console;
uses Std.Math.Complex as C;

begin
  const Z: C.Value := C.Create(3.0, 4.0);
  const W: C.Value := C.Create(1.0, -2.0);
  Console.WriteLn($'{Z / W:F1}');
end;

end program;

```

```text stdout
-1.0+2.0i
```

## Coordinates and arithmetic

| Operation | Meaning |
| --- | --- |
| `Create(X, Y)` | Cartesian value x + yi |
| `FromPolar(Radius, Angle)` | Nonnegative radius and angle in radians |
| `Magnitude(Z)`, `MagnitudeSquared(Z)` | Distance to zero and its square |
| `Phase(Z)` | Principal angle from `Atan2(Imaginary, Real)`, in radians |
| `Conjugate(Z)` | Reflect across the real axis |
| `Scale(Z, Factor)` | Multiply by a real `float64` factor |
| `Negate(Z)`, `Reciprocal(Z)` | Additive and multiplicative inverse |
| `Add`, `Subtract`, `Multiply`, `Divide` | Same as `+`, binary `-`, `*`, `/` |

Both operands must be complex. Use `C.Create(X, 0.0)` to lift a real value.
Unary `-` calls `Negate`. Equality compares the two components exactly.
There is no ordering, so `C.Value` does not satisfy the [Numeric constraint](../../language/types/constraints.md).
For approximate comparisons, test the magnitude of
the difference against a tolerance appropriate for your input.

## Functions and limits

- `Sqrt(Z)` returns the principal square root with a nonnegative real part.
  On the negative real axis the sign of the imaginary zero selects the side
  of the branch cut. For example, the roots of `-4+0i` and `-4-0i` are
  `0+2i` and `0-2i`, respectively.
- `Exp(Z)` and `Log(Z)` compute the exponential and principal natural logarithm.
  The imaginary part of `Log` lies between −π and π.
- `Pow(Base, Exponent)` uses the principal logarithm for nonzero bases.
  A zero exponent returns one, including zero raised to zero. A zero base
  otherwise requires a positive real exponent and returns zero.
- `Sin(Z)`, `Cos(Z)` and `Tan(Z)` use radians.

Division, reciprocal and logarithm require a nonzero denominator or argument.
Invalid inputs violate a [precondition](../../language/functions/contracts.md).
The [finite real arithmetic limits](../math.md) apply to intermediate values.
Prefer `Magnitude` when squaring a component could overflow.
For very large or small inputs, `Divide` scales the products for each component separately.
This keeps a small component even when the other component is much larger.

## Formatting and examples

Without a format code, [interpolation](../../language/basics/interpolation.md) shows the record fields.
For example, `$'{Z}'` can produce `(Real: 1.25, Imaginary: -2.5)`.
Use `$'{Z:F2}'` to write `1.25-2.50i`. A real format code applies to both components.
Alignment pads the entire value. In [runtime patterns](../text/format.md#composite-formatting),
`Format.TryText` uses `a+bi` or `a-bi` and defaults to `RoundTrip` for each component.

- [Coordinates and division](../../../../examples/std/math/complex/coordinates.fpas)
- [Mandelbrot escape times](../../../../examples/std/math/complex/mandelbrot.fpas)

## Source

[Implementation](../../../../src/fpas/std/math/complex.fpas) ·
[Math tests](../../../../tests/fpas/std/math/complex.fpas) ·
[Compiler tests](../../../../tests/bootstrap/complex.fpas) ·
[Shared fixture](../../../../tests/fpas/compiler/complex_numbers.fpas)

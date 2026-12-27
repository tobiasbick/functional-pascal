# Std.Math.Interpolation

Import `Std.Math.Interpolation` as `Interp`.
The unit provides piecewise linear interpolation, C2-continuous cubic splines, and 1D and 2D Bézier curve evaluation.
Use [`Std.Math.Linear`](linear.md) for `Vector2` values passed to 2D Bézier routines.

```pascal run
program InterpolationDemo;

uses Std.Console as Console;
uses Std.Math.Interpolation as Interp;
uses Std.Math.Linear as Linear;

begin
  const Lin: Interp.PiecewiseLinear := Interp.PiecewiseLinear.Create(
    [0.0, 2.0, 4.0],
    [0.0, 4.0, 2.0]
  ).Unwrap();
  const LinMid: float64 := Lin.Evaluate(1.0, Interp.ExtrapolationPolicy.Reject).Unwrap();
  const LinClamped: float64 := Lin.Evaluate(6.0, Interp.ExtrapolationPolicy.Clamp).Unwrap();

  const Spline: Interp.CubicSpline := Interp.CubicSpline.Create(
    [0.0, 1.0, 2.0, 3.0],
    [0.0, 1.0, 4.0, 9.0],
    Interp.SplineBoundary.Clamped(0.0, 6.0)
  ).Unwrap();
  const SplineVal: float64 := Spline.Evaluate(1.5, Interp.ExtrapolationPolicy.Reject).Unwrap();
  const SplineSlope: float64 := Spline.Derivative(1.5, Interp.ExtrapolationPolicy.Reject).Unwrap();

  const Curve1D: float64 := Interp.CubicBezier1D(0.0, 1.0, 2.0, 4.0, 0.5);
  const Curve2D: Linear.Vector2 := Interp.Bezier2D(
    [Linear.Vec2(0.0, 0.0), Linear.Vec2(0.0, 2.0), Linear.Vec2(2.0, 2.0)],
    0.5
  ).Unwrap();

  Console.WriteLn($"linear mid={LinMid:F2} clamped={LinClamped:F2}");
  Console.WriteLn($"spline(1.5)={SplineVal:F2} slope={SplineSlope:F2}");
  Console.WriteLn($"bezier1d={Curve1D:F4} bezier2d=({Curve2D.X:F2}, {Curve2D.Y:F2})");
end;

end program;

```

```text stdout
linear mid=2.00 clamped=2.00
spline(1.5)=2.25 slope=3.00
bezier1d=1.6250 bezier2d=(0.50, 1.50)
```

## Piecewise linear and cubic splines

Both `PiecewiseLinear` and `CubicSpline` copy input knot and value arrays at construction time.
Knots must contain at least two strictly increasing `float64` coordinates with a matching value count.

| Routine | Behavior |
| --- | --- |
| `PiecewiseLinear.Create(Knots, Values)` | Construct a piecewise linear interpolant over strictly increasing knots |
| `Lin.SampleCount()`, `Lin.LowerBound()`, `Lin.UpperBound()` | Return knot count or domain endpoints |
| `Lin.Evaluate(X, Policy)` | Evaluate the linear segment containing `X` with `Policy` outside `[LowerBound, UpperBound]` |
| `CubicSpline.Create(Knots, Values, Boundary)` | Solve the tridiagonal system for C2 cubic segments under `Boundary` |
| `Sp.SampleCount()`, `Sp.LowerBound()`, `Sp.UpperBound()` | Return knot count or domain endpoints |
| `Sp.Evaluate(X, Policy)` | Evaluate the cubic polynomial at `X` |
| `Sp.Derivative(X, Policy)` | Evaluate the first derivative at `X` |
| `Sp.SecondDerivative(X, Policy)` | Evaluate the second derivative at `X` |

### Boundary and extrapolation policies

| Type and variant | Behavior |
| --- | --- |
| `SplineBoundary.Natural` | Set the second derivative to `0.0` at both endpoints |
| `SplineBoundary.Clamped(StartSlope, EndSlope)` | Fix the first derivative at both endpoints |
| `ExtrapolationPolicy.Reject` | Return `InterpolationError.OutOfDomain` when `X` lies outside `[LowerBound, UpperBound]` |
| `ExtrapolationPolicy.Clamp` | Hold the nearest endpoint value; first and second derivatives return `0.0` outside the domain |
| `ExtrapolationPolicy.Linear` | Extend linearly with the boundary slope; second derivative returns `0.0` outside the domain |

## Bézier curves

All Bézier routines evaluate curves at parameter `T` in `[0.0, 1.0]` with De Casteljau's algorithm.

| Routine | Behavior |
| --- | --- |
| `Bezier1D(ControlPoints, T)` | Evaluate an arbitrary-degree 1D Bézier curve; requires at least 2 control points and `T` in `[0, 1]` |
| `Bezier2D(ControlPoints, T)` | Evaluate an arbitrary-degree 2D Bézier curve over `Linear.Vector2` points |
| `CubicBezier1D(P0, P1, P2, P3, T)` | Evaluate a 1D cubic Bézier curve without allocation; contract requires `0.0 <= T <= 1.0` |
| `CubicBezier2D(P0, P1, P2, P3, T)` | Evaluate a 2D cubic Bézier curve without allocation; contract requires `0.0 <= T <= 1.0` |

## Errors

| `InterpolationError` variant | Meaning |
| --- | --- |
| `LengthMismatch(Expected, Actual)` | `Knots` and `Values` had different lengths |
| `InsufficientSamples(Required, Actual)` | Fewer than two knots or control points were provided |
| `UnsortedOrDuplicateKnot(Index)` | `Knots[Index]` was not strictly greater than `Knots[Index - 1]` |
| `OutOfDomain(X, Lower, Upper)` | Query `X` fell outside `[Lower, Upper]` under `ExtrapolationPolicy.Reject` |
| `InvalidParameter(T)` | Bézier parameter `T` fell outside `[0.0, 1.0]` |

## Source

- [Interpolation](../../../../src/fpas/std/math/interpolation.fpas)
- [Unit tests](../../../../tests/fpas/std/math/interpolation.fpas)
- [Native tests](../../../../tests/native/numerics/phase5.fpas)
- [Example](../../../../examples/std/math/numerics.fpas)
- [Benchmark](../../../../benchmarks/std/math/numerics.fpas)

# Phase 5. Numerical methods

Sections 5.1 through 5.5 are implemented in [Std.Math.Rational](../../pascal/std/math/rational.md), [Std.Math.Numerics](../../pascal/std/math/numerics.md), [Std.Math.Interpolation](../../pascal/std/math/interpolation.md), [Std.Math.DifferentialEquations](../../pascal/std/math/differentialequations.md), and [Std.Math.LogGamma](../../pascal/std/math.md).
Build on [Std.Math](../../pascal/std/math.md), [integer routines](../../pascal/std/math/integer.md) and [general linear algebra](algebra.md).
Use scalar numbers in reusable algorithms. Let callers choose a physical scale and restore the result quantity.

## 5.1 Exact fractions

Propose `Std.Math.Rational` for exact ratios within a documented integer range.
Choose the integer width after testing conversion factors and chemical coefficients.
Reduce by the greatest common divisor. Keep the denominator positive and represent zero as zero over one.
Cancel common factors before multiplication. Account for the smallest signed integer when normalizing signs.
Check zero denominators, comparisons near the range limit, overflow and explicit floating-point conversion.

## 5.2 Numerical analysis

Propose `Std.Math.Numerics` for controlled approximations.
Accept absolute and relative tolerances and a finite evaluation budget. Report the estimate, work count and termination reason.
State the assumptions behind each error estimate.

| Routine | First algorithm | Independent check |
| --- | --- | --- |
| Root of a continuous function | Bisection with an initial bracket | Find the positive square root of two. Test an endpoint root and a missing bracket. |
| Derivative | Centered differences with a step comparison | Compare a polynomial with its analytic derivative. Detect a step too small to change the input. |
| Definite integral | Adaptive Simpson integration | Integrate a quadratic and a quartic on the unit interval. Check refinement separately. |

Reject invalid tolerances. Distinguish invalid inputs, loss of progress and exhaustion of the evaluation budget.
Do not treat a small interval as proof of continuity. Document discontinuities and singular endpoints as separate cases.

### Verify adaptive integration

1. Integrate `x²` from zero to one. Check the result against `1/3` and repeat with reversed bounds.
2. Integrate `x⁴` over the same interval. One Simpson panel gives `5/24`. The exact integral is `1/5`.
3. Compare one panel with two half panels. Estimate the error as the absolute difference divided by 15.
4. Set the absolute tolerance to `1e-8` and the relative tolerance to zero. Require subdivision when the estimate exceeds the local budget.
5. Split the absolute budget between children. Reuse shared samples. Check the result against `1/5` within `1e-8`.
   Count callback calls independently. Require more than five and compare the count with the reported total.
6. Limit the same run to five evaluations. Require a budget error before the sixth call.
7. Test a zero-width interval and a smooth function with varying curvature, such as `exp(x)` on the unit interval. Use an independent reference for `e − 1`.

## 5.3 Interpolation and differential equations

- Use `Std.Math.Interpolation` for ordered samples, cubic splines and Bézier curves. Reuse scalar linear interpolation.
- Specify boundary conditions and extrapolation policy. Test repeated knots, endpoints, continuity and known straight lines.
- Use `Std.Math.DifferentialEquations` for initial-value problems. Start with fixed-step Euler and fourth-order Runge-Kutta.
- Define the derivative callback, state size, scratch storage, final partial step and maximum step count.
- Compare constant acceleration and exponential decay with their analytic solutions. Halve the step and measure convergence.
- Document limits for unstable or stiff systems. Keep adaptive stepping as a later extension for a workload with varying time scales.

For adaptive stepping, compare an embedded Runge–Kutta pair with the fixed-step reference.
Define per-component absolute tolerances, a relative tolerance, step bounds and a budget for rejected steps.
Test a rejected step without advancing state, the final partial step and failure at the minimum step size.

## 5.4 Summation and special functions

- Compare left-to-right addition and Neumaier compensated summation against independently computed sums.
- Use `[1e16, 1, -1e16]` with exact sum 1. Include mixed signs, repeated small terms and large partial sums.
- Document the accumulator, evaluation order and overflow limits. Share the summation routine with [statistics](statistics.md).
- Reuse `Erf`, `Erfc`, `Gamma`, `Log1p` and `Expm1` from [Std.Math](../../pascal/std/math.md).
- Evaluate log gamma for positive arguments when a probability calculation needs the logarithm beyond the range of `Gamma`.
- Check near zero, near one and at large arguments against independent high-precision values. Document excluded poles and range errors.

## 5.5 Optimization and nonlinear systems

| Problem | First method | Acceptance case |
| --- | --- | --- |
| Bounded scalar minimization | Golden-section search on a unimodal interval | Minimize `(x − 2)²` on [0, 5]. Include a boundary minimum and a flat function. |
| Square nonlinear system | Damped Newton iteration with a supplied Jacobian and the [dense solver](algebra.md#42-first-solver) | Solve `x² + y² = 5` and `x − y = 1` from [1.5, 0.5]. Check [2, 1] and both residuals. |

Specify variable scaling, stopping conditions, evaluation counts and the policy for multiple solutions.
Check singular Jacobians, steps outside the callback domain and stalled progress with a large residual.
Document the assumptions needed for convergence. Report the final point, objective or residual, and termination reason.

## 5.6 Acceptance

Apply the [numerical checks](verification.md) to every routine. Record the worst observed error and failing input range.
Measure small calls and large arrays separately. Preserve the documented reduction order when comparing [CPU SIMD paths](../../pascal/program-structure/compiler/native-vector-loops.md).
Supply the motion solver to [physics](physics.md) and the exact ratio tests to [chemistry](chemistry.md).

## 5.7 Measurements and verification (Windows x86-64)

Measured with [numerics.fpas](../../../benchmarks/std/math/numerics.fpas) on `windows-x86_64`.
The uncached `--release --cache-max-mb 0` build took `2486.45 ms` and produced a `933,396`-byte executable.
The `--quick` checksum is `337108119`, and the full checksum is `135158425`.
Timings report medians from `5` alternating paired SIMD and `FPAS_SIMD=scalar` runs after warm-up.
Both paths preserve the bit-identical reduction order (`0.99x..1.00x` ratio).
End-to-end process medians were `455.82 ms` (SIMD) vs `454.63 ms` (scalar).

### Workload timings and observed errors

| Operation | Workload | SIMD median (ms) | Worst observed error |
| --- | --- | --- | --- |
| `sum_naive_large` | `262,144 x 16` | `16.726` | `6.14e+4` (demonstrates cancellation) |
| `sum_neumaier_large` | `262,144 x 16` | `17.863` | `0.00e+0` (`+6.8%` cost vs naive) |
| `rational_small` | `4,096x` | `162.118` | `0.00e+0` |
| `simpson_small` | `2,048x` | `110.674` | `x^4`: `2.78e-17`; `exp(x)`: `1.74e-12` |
| `newton_small` | `1,024x` | `25.289` | `0.00e+0` (point and residual) |
| `spline_build_eval` | `1,024` knots + `16,384` queries | `3.775` | knot: `0.00e+0`; eval: `3.32e-11` |
| `ode_rk4_fixed` | `[0, 10]`, `h = 0.01`, `32x` | `71.189` | state: `7.03e-10`; energy drift: `1.39e-11` |
| `ode_rk45_adaptive` | `tol = 1e-10`, `32x` | `27.154` | state: `3.56e-10`; energy drift: `8.11e-10` (`2.62x` faster than fixed RK4) |

### Profile and memory (`profile.json`)

The profiled full run took `1781.15 ms` wall time.
ARC accounted for `3.74%` (`66.59 ms`).
The runtime recorded `3,365,568` managed allocations (`307.44 MiB` cumulative, `6.02 MiB` peak managed heap, `0` live at exit) and `13.06 MiB` peak RSS.

### Open limitations

- Paired Linux measurements remain open.
- Stiff ODE systems require implicit solvers beyond explicit Euler, RK4, and RK45.

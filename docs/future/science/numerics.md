# Phase 3. Numerics and statistics

Build on [Std.Math](../../pascal/std/math.md), [integer routines](../../pascal/std/math/integer.md) and [seeded random samples](../../pascal/std/math/random.md).
Use scalar numbers in reusable algorithms. Let callers choose a physical scale and restore the result quantity.

## 3.1 Exact fractions

Propose `Std.Math.Rational` for exact ratios within a documented integer range.
Choose the integer width after testing conversion factors and chemical coefficients.
Reduce by the greatest common divisor. Keep the denominator positive and represent zero as zero over one.
Cancel common factors before multiplication. Account for the smallest signed integer when normalizing signs.
Check zero denominators, comparisons near the range limit, overflow and explicit floating-point conversion.

## 3.2 Numerical analysis

Propose `Std.Math.Numerics` for controlled approximations.
Accept absolute and relative tolerances and a finite evaluation budget. Report the estimate, work count and termination reason.
State the assumptions behind each error estimate.

| Routine | First algorithm | Independent check |
| --- | --- | --- |
| Root of a continuous function | Bisection with an initial bracket | Find the positive square root of two. Test an endpoint root and a missing bracket. |
| Derivative | Centered differences with a step comparison | Compare a polynomial with its analytic derivative. Detect a step too small to change the input. |
| Definite integral | Adaptive Simpson integration | Integrate the square function from zero to one. Reverse the bounds and exhaust the budget. |

Reject invalid tolerances. Distinguish invalid inputs, loss of progress and exhaustion of the evaluation budget.
Do not treat a small interval as proof of continuity. Document discontinuities and singular endpoints as separate cases.

## 3.3 Interpolation and differential equations

- Use `Std.Math.Interpolation` for ordered samples, cubic splines and Bézier curves. Reuse scalar linear interpolation.
- Specify boundary conditions and extrapolation policy. Test repeated knots, endpoints, continuity and known straight lines.
- Use `Std.Math.DifferentialEquations` for initial-value problems. Start with fixed-step Euler and fourth-order Runge-Kutta.
- Define the derivative callback, state size, scratch storage, final partial step and maximum step count.
- Compare constant acceleration and exponential decay with their analytic solutions. Halve the step and measure convergence.
- Document limits for unstable or stiff systems. Defer adaptive stepping until a workload demonstrates the need.

## 3.4 Statistics and distributions

1. Add count, mean, extrema, median, quantiles and variance to `Std.Math.Statistics`.
2. Specify sample and population denominators, the quantile convention, empty inputs and single observations.
3. Compare a stable streaming accumulator with a two-pass reference. Include large offsets and small differences.
4. Add covariance, correlation and simple linear regression. Report constant inputs and singular fits explicitly.
5. Check published cases from the [NIST statistical reference datasets](https://www.itl.nist.gov/div898/strd/).
6. Evaluate `Std.Math.Statistics.Distributions` for uniform, normal and binomial distributions.
7. Specify parameters, support, density or mass, cumulative probability and sampling with an explicit generator.
8. Test known probabilities, tails and invalid parameters. Use fixed seeds for reproducibility and analytic checks for correctness.

## 3.5 Acceptance

Apply the [numerical checks](verification.md) to every routine. Record the worst observed error and failing input range.
Measure small calls and large arrays separately. Preserve the documented reduction order when comparing [CPU SIMD paths](../../pascal/program-structure/compiler/native-vector-loops.md).
Supply the motion solver to [physics](physics.md) and the exact ratio tests to [chemistry](chemistry.md).

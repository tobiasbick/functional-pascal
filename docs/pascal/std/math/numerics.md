# Std.Math.Numerics

Import `Std.Math.Numerics` as `Numerics`.
The unit provides compensated summation, checked `LogGamma`, scalar root finding, numerical differentiation, adaptive Simpson quadrature, bounded scalar minimization, and damped Newton solvers for square nonlinear systems.
Use [`Std.Math.Linear.Dense`](linear/dense.md) for standalone dense linear algebra.

```pascal run
program NumericsPageDemo;

uses Std.Console as Console;
uses Std.Math.Linear.Dense as Dense;
uses Std.Math.Numerics as Numerics;

function Quartic(X: float64): result of (float64, string);
begin
  const Sq: float64 := X * X;
  return Ok(Sq * Sq);
end function;

function SystemResidual(Point: Dense.Vector): result of (Dense.Vector, string);
begin
  const X: float64 := Point.Get(0);
  const Y: float64 := Point.Get(1);
  return Ok(Dense.Vector.FromArray([X * X + Y * Y - 5.0, X - Y - 1.0]).Unwrap());
end function;

function SystemJacobian(Point: Dense.Vector): result of (Dense.Matrix, string);
begin
  const X: float64 := Point.Get(0);
  const Y: float64 := Point.Get(1);
  return Ok(Dense.Matrix.FromRows([[2.0 * X, 2.0 * Y], [1.0, -1.0]]).Unwrap());
end function;

begin
  const Sum: float64 := Numerics.SumNeumaier([1.0e16, 1.0, -1.0e16]);
  const Tol: Numerics.Tolerances := Numerics.Tolerances(Absolute := 1.0e-10, Relative := 1.0e-10);
  const Area: Numerics.ScalarResult := Numerics.IntegrateAdaptiveSimpson(
    0.0,
    1.0,
    Tol,
    1000,
    Quartic
  ).Unwrap();
  const Guess: Dense.Vector := Dense.Vector.FromArray([1.5, 0.5]).Unwrap();
  const Opts: Numerics.NewtonOptions := Numerics.NewtonOptions(ResidualTolerance := 1.0e-12);
  const Root: Numerics.NonlinearResult := Numerics.SolveNonlinearNewton(
    Guess,
    Opts,
    SystemResidual,
    SystemJacobian
  ).Unwrap();

  Console.WriteLn($"neumaier={Sum:F1}");
  Console.WriteLn($"integral={Area.Value:F6} evals={Area.Evaluations}");
  Console.WriteLn(
    $"newton=[{Root.Point.Get(0):F4}, {Root.Point.Get(1):F4}] iters={Root.Iterations}"
  );
end;

end program;

```

```text stdout
neumaier=1.0
integral=0.200000 evals=257
newton=[2.0000, 1.0000] iters=5
```

## Summation and special functions

| Routine or type | Behavior |
| --- | --- |
| `NeumaierAccumulator.Zero()` | Return a zero-initialized compensated floating-point accumulator |
| `Acc.Add(Term)`, `Acc.Total()` | Fold one `float64` term with Neumaier compensation or read the compensated total |
| `SumLeftToRight(Values)` | Sum elements left-to-right; return `0.0` for an empty array |
| `SumNeumaier(Values)` | Sum elements with Neumaier compensation; return `0.0` for an empty array |
| `CheckedLogGamma(Value)` | Compute `ln(Gamma(Value))` for `Value > 0.0`, or return `NumericsError.DomainError(Value)` |

## Calculus

All calculus routines accept a scalar callback `function(X: float64): result of (float64, string)` and return `result of (ScalarResult, NumericsError)`.

| Routine | Behavior |
| --- | --- |
| `BisectRoot(Lower, Upper, Tol, MaxEvaluations, Func)` | Find a root on `[Lower, Upper]` when endpoint signs differ or an endpoint is already zero |
| `CenteredDerivative(Point, Step, Func)` | Estimate `f'(Point)` with centered differences at `Step` and `Step / 2` in 4 evaluations |
| `IntegrateAdaptiveSimpson(Lower, Upper, Tol, MaxEvaluations, Func)` | Estimate the definite integral from `Lower` to `Upper` with Richardson-extrapolated adaptive Simpson quadrature |

- `IntegrateAdaptiveSimpson` supports equal bounds (returns `0.0` with 0 evaluations) and reversed bounds (`Lower > Upper` negates the integral over `[Upper, Lower]`).
- `CenteredDerivative` estimates error as `|D(h/2) - D(h)| / 3` and returns `StepTooSmall` if `Point +/- Step` or `Point +/- Step / 2` equals `Point`.

## Optimization and nonlinear systems

| Routine | Behavior |
| --- | --- |
| `MinimizeGoldenSection(Lower, Upper, Tol, MaxEvaluations, Objective)` | Minimize a unimodal scalar function over `[Lower, Upper]`, returning `MinimumResult` |
| `SolveNonlinearNewton(InitialGuess, Options, ResidualFn, JacobianFn)` | Solve a square system `F(X) = 0` with damped Newton steps and an explicit Jacobian, returning `NonlinearResult` |

- `Tolerances` sets nonnegative `Absolute` (`1.0e-10`) and `Relative` (`1.0e-10`) bounds. At least one tolerance must be positive.
- `NewtonOptions` sets `ResidualTolerance` (`1.0e-10`), `StepTolerance` (`1.0e-12`), `MaxIterations` (`50`), `MaxEvaluations` (`200`), `MaxBacktracks` (`20`), and optional positive `VariableScales`.
- `TerminationReason` distinguishes `ExactHit`, `ToleranceMet`, and `BracketConverged` on `ScalarResult`, `MinimumResult`, and `NonlinearResult`.

## Errors, budgets, and limits

| `NumericsError` variant | Meaning |
| --- | --- |
| `InvalidTolerance` | Tolerance was negative, or both absolute and relative tolerances were zero |
| `InvalidBudget(Limit)` | Evaluation, iteration, or backtrack budget was outside its valid range |
| `InvalidInterval(Lower, Upper)` | Interval bounds were inverted or derivative step was nonpositive |
| `MissingBracket(LowerValue, UpperValue)` | Bisection endpoints had the same nonzero sign |
| `StepTooSmall(Point, Step)` | Derivative step did not change `Point` in `float64` |
| `BudgetExceeded(Evaluations)` | Evaluation or iteration budget ran out before tolerances were met |
| `LossOfProgress(Evaluations, LastError)` | Subinterval collapsed, recursion depth exceeded 50, or line search stalled |
| `SingularJacobian(Iteration)` | Dense LU factorization rejected the Jacobian at `Iteration` |
| `DimensionMismatch(Expected, Actual)` | Residual, Jacobian, or `VariableScales` dimension did not match the system size |
| `EmptyInput` | Nonlinear solver received a zero-length initial guess |
| `DomainError(Value)` | Scalar domain check failed, such as `Value <= 0.0` in `CheckedLogGamma` or nonpositive variable scale |
| `CallbackFailed(Message)` | User callback returned `Error(Message)` |

- Adaptive Simpson quadrature assumes a piecewise-smooth integrand and caps subdivision at depth 50. Jump discontinuities, sharp cusps, or singularities can return `BudgetExceeded` or `LossOfProgress`.
- `MinimizeGoldenSection` assumes a unimodal objective on `[Lower, Upper]`. On multimodal functions it converges to one local bracket.
- `SolveNonlinearNewton` factors each Jacobian with `Dense.FactorLu` and backtracks by halving the step to decrease `||F(X)||_inf`.
- Extract canonical SI `float64` values from [`Std.Units`](../units.md) quantities before entering numerical callbacks.

## Source

- [Public facade](../../../../src/fpas/std/math/numerics.fpas)
- [Model types](../../../../src/fpas/std/math/numerics/model.fpas)
- [Summation](../../../../src/fpas/std/math/numerics/summation.fpas)
- [Calculus](../../../../src/fpas/std/math/numerics/calculus.fpas)
- [Optimization](../../../../src/fpas/std/math/numerics/optimize.fpas)
- [Unit tests](../../../../tests/fpas/std/math/numerics.fpas)
- [Native tests](../../../../tests/native/numerics/phase5.fpas)
- [Example](../../../../examples/std/math/numerics.fpas)
- [Benchmark](../../../../benchmarks/std/math/numerics.fpas)

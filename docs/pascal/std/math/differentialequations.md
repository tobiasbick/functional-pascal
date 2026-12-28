# Std.Math.DifferentialEquations

Import `Std.Math.DifferentialEquations` as `Ode`.
Use an explicit solver for `dy/dt = Derivative(t, y)` or implicit backward Euler for constant linear systems `dy/dt = A y`.
All solvers support both forward (`EndTime >= StartTime`) and backward (`EndTime < StartTime`) integration.

```pascal run
program OdeDemo;

uses Std.Console as Console;
uses Std.Math as Math;
uses Std.Math.DifferentialEquations as Ode;

function Decay(T: float64; State: array of float64): result of (array of float64, string);
begin
  return Ok([-State[0]]);
end function;

begin
  const Exact: float64 := Math.Exp(-1.0);
  const Euler: Ode.OdeResult := Ode.SolveEuler(
    0.0,
    1.0,
    [1.0],
    Ode.FixedStepOptions(StepSize := 0.01),
    Decay
  ).Unwrap();
  const Rk4: Ode.OdeResult := Ode.SolveRk4(
    0.0,
    1.0,
    [1.0],
    Ode.FixedStepOptions(StepSize := 0.15),
    Decay
  ).Unwrap();
  const Rk45: Ode.OdeResult := Ode.SolveRk45(
    0.0,
    1.0,
    [1.0],
    Ode.AdaptiveOptions(
      InitialStep := 0.1,
      MinStep := 1.0e-6,
      MaxStep := 0.5,
      AbsoluteTolerances := [1.0e-10],
      RelativeTolerance := 1.0e-8
    ),
    Decay
  ).Unwrap();

  Console.WriteLn($"exact={Exact:F6}");
  Console.WriteLn($"euler={Euler.FinalState[0]:F4} steps={Euler.AcceptedSteps}");
  Console.WriteLn(
    $"rk4={Rk4.FinalState[0]:F6} steps={Rk4.AcceptedSteps} partial={Rk4.HadPartialFinalStep}"
  );
  Console.WriteLn(
    $"rk45={Rk45.FinalState[0]:F6} accepted={Rk45.AcceptedSteps} rejected={Rk45.RejectedSteps}"
  );
end;

end program;

```

```text stdout
exact=0.367879
euler=0.3660 steps=100
rk4=0.367881 steps=7 partial=true
rk45=0.367879 accepted=11 rejected=0
```

## Solvers

All solvers return `result of (OdeResult, OdeError)`.
The explicit methods accept a callback `function(T: float64; Y: array of float64): result of (array of float64, string)`.

| Routine | Method | Evaluations per accepted step |
| --- | --- | --- |
| `SolveEuler(StartTime, EndTime, InitialState, Options, Derivative)` | 1st-order explicit Euler | `1` |
| `SolveBackwardEulerLinear(StartTime, EndTime, InitialState, Options, System)` | 1st-order implicit Euler for a constant matrix | `0` callbacks and one linear solve |
| `SolveRk4(StartTime, EndTime, InitialState, Options, Derivative)` | Classical 4th-order Runge–Kutta | `4` |
| `SolveRk45(StartTime, EndTime, InitialState, Options, Derivative)` | Adaptive embedded Dormand–Prince 5(4) with FSAL stage reuse | `6` (after 1 initial evaluation) |

## Stiff linear systems

Pass a constant square [`Dense.Matrix`](linear/dense.md) with one row per state component.
For each signed time step `h`, backward Euler solves `(I - h A) y_next = y`.
The solver reuses a pivoted LU factorization for all full steps.
It factors the matrix for a shorter final step only if that step occurs.
The input state and matrix remain unchanged.

The example has two decay rates. At `h = 0.1`, explicit Euler multiplies the fast component by `-99` on each step.
Backward Euler multiplies it by `1 / 101`.

```pascal run
program StiffDecay;

uses Std.Console as Console;
uses Std.Math.DifferentialEquations as Ode;
uses Std.Math.Linear.Dense as Dense;

begin
  const System: Dense.Matrix := Dense.Matrix.FromRows([[-1.0, 0.0], [0.0, -1000.0]]).Unwrap();
  const Solution: Ode.OdeResult := Ode.SolveBackwardEulerLinear(
    0.0,
    1.0,
    [1.0, 1.0],
    Ode.FixedStepOptions(StepSize := 0.1),
    System
  ).Unwrap();
  Console.WriteLn(
    $"slow={Solution.FinalState[0]:F6} fast={Solution.FinalState[1]:E3} steps={Solution.AcceptedSteps}"
  );
end;

end program;

```

```text stdout
slow=0.385543 fast=9.053E-21 steps=10
```

Stability does not guarantee accuracy. Halve the step size and compare the final states.
The fixed-step method has no error controller or nonlinear iteration.

## Options, budgets, and results

- `FixedStepOptions` sets positive `StepSize` and positive `MaxSteps` (default `100000`).
- `AdaptiveOptions` sets positive `InitialStep`, `MinStep`, and `MaxStep` with `MinStep <= InitialStep <= MaxStep`.
- `AdaptiveOptions.AbsoluteTolerances` accepts either one value (broadcast to all components) or one value per state component. Each component must satisfy `AbsTol >= 0.0`, `RelativeTolerance >= 0.0`, and `AbsTol + RelativeTolerance > 0.0`.
- `AdaptiveOptions.MaxSteps` (default `100000`) bounds accepted steps. `MaxRejectedSteps` (default `1000`) bounds rejected trial steps.
- `OdeResult` returns `FinalTime`, `FinalState`, `AcceptedSteps`, `RejectedSteps`, `Evaluations`, and `HadPartialFinalStep`.
- When `StartTime = EndTime`, every solver returns immediately with zero steps, zero evaluations, and `FinalState = InitialState`.
- Every solver shortens the final step to land exactly on `EndTime` and sets `HadPartialFinalStep` to `true` when the remaining span is shorter than the nominal step.

## Errors and stability limits

| `OdeError` variant | Meaning |
| --- | --- |
| `EmptyState` | `InitialState` had length zero |
| `InvalidStepSize(StepSize)` | Step size was nonpositive or violated `MinStep <= InitialStep <= MaxStep` |
| `InvalidBudget(Limit)` | `MaxSteps <= 0` or `MaxRejectedSteps < 0` |
| `InvalidTolerance` | Tolerance count or values failed validation |
| `StateLengthMismatch(Expected, Actual)` | Derivative callback returned a vector of a different length |
| `MaxStepsExceeded(StepsTaken, CurrentTime)` | Accepted step budget ran out before reaching `EndTime` |
| `MaxRejectionsExceeded(Rejections, CurrentTime)` | Adaptive solver exceeded `MaxRejectedSteps` |
| `StepSizeTooSmall(StepSize, CurrentTime)` | Adaptive step fell below `MinStep`, or RK45 or backward Euler could not advance time |
| `CallbackFailed(Time, Message)` | Derivative callback returned `Error(Message)` at `Time` |
| `InvalidSystem(Expected, Rows, Columns)` | The implicit solver needs an `Expected` by `Expected` matrix |
| `SingularStep(StepSize)` | The step matrix has a zero or below-threshold pivot at this signed step size |
| `OutOfRange` | A time span, initial value or entry of the implicit step matrix exceeds the finite `float64` range |

- Use explicit methods for non-stiff systems. Stiff systems can exhaust the RK45 step or rejection budget.
- Diverging states and poorly scaled LU operations can overflow `float64` and raise runtime diagnostic `FP5101` or `FP5206`.
- Extract canonical `float64` values from [`Std.Units`](../units.md) quantities before entering the derivative callback.

## Source

- [Differential equations](../../../../src/fpas/std/math/differentialequations.fpas)
- [Unit tests](../../../../tests/fpas/std/math/differentialequations.fpas)
- [Native tests](../../../../tests/native/numerics/phase5.fpas)
- [Example](../../../../examples/std/math/numerics.fpas)
- [Benchmark](../../../../benchmarks/std/math/numerics.fpas)

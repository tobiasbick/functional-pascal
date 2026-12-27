# Std.Physics

The `Std.Physics` family provides typed classical-physics formulas over [`Std.Units`](units.md) and [`Std.Units.Vectors`](units/vectors.md).
This page covers `Std.Physics.Constants`, `Std.Physics.Mechanics`, and `Std.Physics.Gravity`.
See [domain physics units](physics/domains.md) for thermodynamics, electricity, fluids, optics, and acoustics.

```pascal run
program PhysicsPageDemo;

uses Std.Console as Console;
uses Std.Physics.Constants as Constants;
uses Std.Physics.Gravity as Gravity;
uses Std.Physics.Mechanics as Mechanics;
uses Std.Units as Units;
uses Std.Units.Vectors as Vec;

begin
  const GInfo: Constants.PhysicalConstant := Constants.GravitationalConstantInfo();
  const Position: Units.Length := Mechanics.ConstantAccelerationPosition1D(
    Units.Length.Zero(),
    Units.Speed.Zero(),
    Units.Acceleration.FromMetersPerSecondSquared(2.0),
    Units.DurationFromSeconds(3)
  ).Unwrap();
  const StaticStick: Mechanics.StaticFrictionResult := Mechanics.StaticFriction3D(
    Vec.Direction3.UnitZ(),
    Units.Force.FromNewtons(10.0),
    Vec.Force3.FromNewtons(3.0, 0.0, 0.0),
    0.5
  ).Unwrap();
  const GMeasured: boolean := GInfo.Kind is Constants.ConstantKind.Measured;
  const OrbitSpeed: Units.Speed := Gravity.CircularOrbitSpeed(
    Units.Mass.FromKilograms(5.972e24),
    Units.Length.FromMeters(7.0e6)
  ).Unwrap();
  const Escape: Units.Speed := Gravity.EscapeSpeed(
    Units.Mass.FromKilograms(5.972e24),
    Units.Length.FromMeters(7.0e6)
  ).Unwrap();

  Console.WriteLn($"edition={Constants.Edition} G_measured={GMeasured}");
  Console.WriteLn($"x={Position.ToMeters():F1} m slips={StaticStick.Slips}");
  Console.WriteLn(
    $"v_orb={OrbitSpeed.ToMetersPerSecond():F2} m/s v_esc={Escape.ToMetersPerSecond():F2} m/s"
  );
end;

end program;

```

```text stdout
edition=CODATA 2022 G_measured=true
x=9.0 m slips=false
v_orb=7545.95 m/s v_esc=10671.58 m/s
```

## Shared error model

All public `Std.Physics.*` units re-export `PhysicsError` from the private `Std.Physics.Model` unit.
Routines return `result of (T, PhysicsError)` for recoverable domain, singularity, and range failures.
Intermediate calculations use `float128` before checked conversion back to `float64`.

| `PhysicsError` variant | Meaning |
| --- | --- |
| `ZeroDivisor` | A denominator quantity was zero |
| `SingularSeparation` | Two point masses coincided at zero distance |
| `NonPositiveValue` | A strictly positive parameter received zero or a negative value |
| `NegativeValue` | A nonnegative parameter received a negative value |
| `NonPositiveDuration` | A rate calculation received a zero or negative duration |
| `EmptyInput` | An array input was empty |
| `OutOfDomain(Detail)` | An input fell outside the model validity domain |
| `OutOfRange` | An intermediate or output value exceeded finite `float64` bounds |

## Std.Physics.Constants

Import `Std.Physics.Constants` as `Constants`.
Values are pinned to the NIST CODATA 2022 edition (`Edition` and `SourceUrl`).
Each constant provides a value routine and a `*Info()` routine returning `PhysicalConstant`.
`Catalogue()` returns descriptors for all pinned constants.

- `ConstantKind.ExactDefining` marks SI defining constants with zero standard uncertainty (`c`, `h`, `k`, `N_A`, `R`).
- `ConstantKind.Measured` marks experimentally measured constants with a published uncertainty (`G`, `M_u`).
- `ExactDecimal` records the reference decimal text. `IsExactInFloat64` is `true` only when `float64` preserves that text without rounding.
- This unit defines no default gravitational acceleration `g`. Callers must pass local `Units.Acceleration` explicitly to gravity-dependent routines.

## Std.Physics.Mechanics

Import `Std.Physics.Mechanics` as `Mechanics`.
The unit models classical 1D and 3D point-mass motion and rigid-plane contact friction.
`Momentum` and `Momentum3` store canonical `kg·m/s` values as distinct records separate from `Units.Force` and `Units.Energy`.

| Category | Routines |
| --- | --- |
| 1D kinematics | `ConstantVelocityPosition1D`, `ConstantAccelerationVelocity1D`, `ConstantAccelerationDisplacement1D`, `ConstantAccelerationPosition1D` |
| 3D kinematics | `ConstantVelocityPosition3D`, `ConstantAccelerationVelocity3D`, `ConstantAccelerationPosition3D` |
| Dynamics | `Force1D`, `Force3D`, `Momentum1D`, `MomentumFromVelocity3D`, `Impulse1D`, `Impulse3D` |
| Work, energy, power | `Work1D`, `Work3D`, `KineticEnergy1D`, `KineticEnergy3D`, `PowerFromWorkAndDuration`, `InstantaneousPower3D` |
| Rotation | `Torque1D`, `Torque3D` |
| Friction | `MaxStaticFriction`, `StaticFriction3D`, `SlidingFriction3D` |

- Kinematics and impulse routines require a nonnegative `Elapsed` duration.
- `PowerFromWorkAndDuration` requires a strictly positive `Elapsed` duration.
- Static and sliding friction are separate routines with distinct inputs.
- `StaticFriction3D` removes the component along `ContactNormal` from `AppliedForce`. If the tangential magnitude is at most `mu_s * N`, it returns `Slips := false` and opposes the tangential load. Otherwise it returns `Slips := true` with magnitude `mu_s * N`.
- `SlidingFriction3D` opposes the tangential component of `RelativeVelocity` with magnitude `mu_k * N`. It returns `Vec.Force3.Zero()` when the tangential speed is zero.

## Std.Physics.Gravity

Import `Std.Physics.Gravity` as `Gravity`.
The unit models Newtonian two-body point-mass gravitation using `Constants.GravitationalConstant()`.
It returns `PhysicsError.SingularSeparation` when separation is zero.

| Routine | Formula and convention |
| --- | --- |
| `PointMassForceMagnitude` | `G * m1 * m2 / r²`, nonnegative magnitude |
| `PointMassForce3D` | Attractive force vector on `Target` toward `Source` |
| `GravitationalAcceleration3D` | Field acceleration at `TargetPosition` toward `SourcePosition` |
| `GravitationalPotentialEnergy` | `-G * m1 * m2 / r`, nonpositive energy |
| `CircularOrbitSpeed` | `sqrt(G * M / r)` for positive `CentralMass` |
| `EscapeSpeed` | `sqrt(2 * G * M / r)` for positive `CentralMass` |
| `SpecificOrbitalEnergy` | `0.5 * |v|² - G * M / |r|` in `J/kg` relative to the origin |

Swapping `Source` and `Target` in `PointMassForce3D` produces the negated vector.

## ODE comparison and game boundary

`Std.Physics.*` provides continuous SI formulas and does not bundle an integrator or depend on `Std.Game`.
For general time-stepping, extract canonical `float64` values inside a [`Std.Math.DifferentialEquations`](math/differentialequations.md) callback (`SolveRk4` or `SolveRk45`).
Compare integrated states and `SpecificOrbitalEnergy` drift against closed-form solutions from `Std.Physics.Mechanics` and `Std.Physics.Gravity`.

Keep [`Std.Game.Physics2D`](game/physics2d.md) separate from `Std.Physics.*`.
Convert continuous SI lengths and durations to pixels and fixed ticks explicitly at the application boundary.
See [the motion example](../../../examples/std/physics/motion.fpas) for closed-form vs ODE comparisons and explicit `MetersToPixels` and `DurationToTicks` conversions.

## Source

- [Shared physics model](../../../src/fpas/std/physics/model.fpas)
- [Physical constants](../../../src/fpas/std/physics/constants.fpas)
- [Classical mechanics](../../../src/fpas/std/physics/mechanics.fpas)
- [Newtonian gravity](../../../src/fpas/std/physics/gravity.fpas)
- [Constants unit tests](../../../tests/fpas/std/physics/constants.fpas)
- [Mechanics unit tests](../../../tests/fpas/std/physics/mechanics.fpas)
- [Gravity unit tests](../../../tests/fpas/std/physics/gravity.fpas)
- [Native physics tests](../../../tests/native/units/physics.fpas)
- [Motion example](../../../examples/std/physics/motion.fpas)
- [Physics benchmark](../../../benchmarks/std/physics/physics.fpas)

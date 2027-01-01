# Std.Units.Vectors

Import `Std.Units.Vectors` as `Vectors` alongside [`Std.Units`](../units.md).
`Std.Units.Vectors` provides typed 2D and 3D physical positions, free vectors, unit directions, rotations, and rigid frame transforms.

```pascal run
program UnitsVectorsDemo;

uses Std.Console as Console;
uses Std.Text.Format as Format;
uses Std.Units as Units;
uses Std.Units.Text as Text;
uses Std.Units.Vectors as Vectors;

begin
  const Step: Vectors.Displacement2 := Vectors.DisplacementBetween2(
    Vectors.Position2.FromMeters(3.0, 4.0),
    Vectors.Position2.Origin()
  );
  const Vel: Vectors.Velocity2 := Vectors.VelocityFromDisplacement2(
    Step,
    Units.DurationFromSeconds(2)
  ).Unwrap();
  const SpeedKmh: string := Text.FormatSpeed(
    Vel.Speed(),
    Units.SpeedUnit.KilometersPerHour,
    Format.RealStyle.Fixed(1)
  ).Unwrap();

  const QuarterTurn: Units.Angle := Units.Angle.FromDegrees(90.0).Unwrap();
  const TurnedVel: Vectors.Velocity2 := Vel.Rotate(Vectors.Rotation2.FromAngle(QuarterTurn));

  const Torque: Vectors.Torque3 := Vectors.Torque3FromLeverAndForce(
    Vectors.Displacement3.FromMeters(2.0, 0.0, 0.0),
    Vectors.Force3.FromNewtons(0.0, 5.0, 0.0)
  ).Unwrap();
  const Shift: Vectors.FrameTransform3 := Vectors.FrameTransform3.Translation(
    Vectors.Displacement3.FromMeters(10.0, 0.0, 0.0)
  );
  const MovedPoint: Vectors.Position3 := Shift.ApplyPosition(
    Vectors.Position3.FromMeters(1.0, 2.0, 3.0)
  );
  const SameVel: Vectors.Velocity3 := Shift.ApplyVelocity(
    Vectors.Velocity3.FromMetersPerSecond(1.5, 2.0, 0.0)
  );

  Console.WriteLn($'speed = {Vel.Speed().ToMetersPerSecond():F1} m/s ({SpeedKmh})');
  Console.WriteLn(
    $'rotated = ({TurnedVel.X().ToMetersPerSecond():F1}, {TurnedVel.Y().ToMetersPerSecond():F1}) m/s'
  );
  Console.WriteLn(
    $'torque = ({Torque.X().ToNewtonMeters():F1}, {Torque.Y().ToNewtonMeters():F1}, {Torque.Z().ToNewtonMeters():F1}) N·m'
  );
  Console.WriteLn(
    $'point = ({MovedPoint.X().ToMeters():F1}, {MovedPoint.Y().ToMeters():F1}, {MovedPoint.Z().ToMeters():F1}) m'
  );
  Console.WriteLn(
    $'velocity = ({SameVel.X().ToMetersPerSecond():F1}, {SameVel.Y().ToMetersPerSecond():F1}, {SameVel.Z().ToMetersPerSecond():F1}) m/s'
  );
end;

end program;

```

```text stdout
speed = 2.5 m/s (9.0 km/h)
rotated = (-2.0, 1.5) m/s
torque = (0.0, 0.0, 10.0) N·m
point = (11.0, 2.0, 3.0) m
velocity = (1.5, 2.0, 0.0) m/s
```

## Coordinate conventions

- Every physical vector stores canonical `float64` SI components in a flat nominal `record`.
- `Rotation2` uses right-handed 2D counterclockwise rotation from a typed `Units.Angle` and precomputes cosine and sine once.
- `Rotation3` uses a right-handed 3D unit quaternion. `Cross(UnitX, UnitY)` points along `UnitZ`.
- `Std.Units.Vectors` imports [`Std.Math.Linear`](../math/linear.md) and [`Std.Units`](../units.md) one way. `Std.Math.Linear` stays independent of physical units.
- Use `FromVector` and `ToVector` to bridge canonical SI components with `Std.Math.Linear.Vector2` and `Vector3`.
- Keep screen-space pixel rounding and fixed integer ticks in [`Std.Game.Physics2D`](../game/physics2d.md#choose-the-units), which uses positive-down Y coordinates and world units per tick.

## Vector and transform types

The compiler rejects mismatched vector kinds and mismatched 2D or 3D dimensions at build time.
`Position2` and `Position3` are affine points, so they define no point addition, scalar multiplication, or magnitude.

| Category | 2D type | 3D type | Canonical SI unit | Notes |
| --- | --- | --- | --- | --- |
| Affine point | `Position2` | `Position3` | `m` | Supports `Origin`, `Subtract`, `Translate`, `DistanceTo`, and `RotateAroundOrigin`. |
| Displacement | `Displacement2` | `Displacement3` | `m` | Free vector supporting `Add`, `Subtract`, `Negate`, `Scale`, `Magnitude`, `Direction`, and `Rotate`. |
| Velocity | `Velocity2` | `Velocity3` | `m/s` | Free vector; `Speed` returns nonnegative `Units.Speed`. |
| Acceleration | `Acceleration2` | `Acceleration3` | `m/s²` | Free vector; `Magnitude` returns nonnegative `Units.Acceleration`. |
| Force | `Force2` | `Force3` | `N` | Free vector; `Magnitude` returns nonnegative `Units.Force`. |
| Torque | — | `Torque3` | `N·m` | 3D free vector distinct from `Units.Energy`; 2D torque uses scalar `Units.Torque`. |
| Unit direction | `Direction2` | `Direction3` | Dimensionless | Unit-length direction with `UnitX`, `UnitY`, `UnitZ` (3D), `Negate`, `Dot`, and `Rotate`. |
| Rotation | `Rotation2` | `Rotation3` | `rad` / unit quaternion | Supports `Identity`, `Compose`, `Inverse`, `ToMatrix3` / `ToMatrix4`, and `Apply*`. |
| Rigid transform | `FrameTransform2` | `FrameTransform3` | `m` offset + rotation | Supports `Identity`, `Translation`, `Rotation`, `Create`, `Compose`, `Inverse`, `ToMatrix3` / `ToMatrix4`, and `Apply*`. |

## Typed operations

Every cross-quantity routine checks units statically through its parameter and return types.

| Relation | 2D routine or method | 3D routine or method | Result type |
| --- | --- | --- | --- |
| Position − Position → Displacement | `Position2.Subtract` / `DisplacementBetween2` | `Position3.Subtract` / `DisplacementBetween3` | `Displacement2` / `Displacement3` |
| Position + Displacement → Position | `Position2.Translate` / `TranslatePosition2` | `Position3.Translate` / `TranslatePosition3` | `Position2` / `Position3` |
| Displacement / Duration → Velocity | `VelocityFromDisplacement2` | `VelocityFromDisplacement3` | `result of (Velocity2 / 3, Units.UnitError)` |
| Velocity × Duration → Displacement | `DisplacementFromVelocity2` | `DisplacementFromVelocity3` | `result of (Displacement2 / 3, Units.UnitError)` |
| Velocity magnitude → Speed | `Velocity2.Speed` | `Velocity3.Speed` | `Units.Speed` |
| DeltaVelocity / Duration → Acceleration | `AccelerationFromVelocityChange2` | `AccelerationFromVelocityChange3` | `result of (Acceleration2 / 3, Units.UnitError)` |
| Acceleration × Duration → DeltaVelocity | `VelocityChangeFromAcceleration2` | `VelocityChangeFromAcceleration3` | `result of (Velocity2 / 3, Units.UnitError)` |
| Mass × Acceleration → Force | `ForceFromMassAndAcceleration2` | `ForceFromMassAndAcceleration3` | `result of (Force2 / 3, Units.UnitError)` |
| Force · Displacement → Energy | `Work2` | `Work3` | `result of (Units.Energy, Units.UnitError)` |
| Lever × Force → Torque | `TorqueZ2` | `Torque3FromLeverAndForce` | `result of (Units.Torque / Torque3, Units.UnitError)` |

### Checked errors and direct arithmetic

- Checked relation routines return `result of (T, Units.UnitError)`.
- Rate divisions (`VelocityFromDisplacement*`, `AccelerationFromVelocityChange*`) return `Error(Units.UnitError.NonPositiveDuration)` for zero or negative durations.
- Time-step products (`DisplacementFromVelocity*`, `VelocityChangeFromAcceleration*`) return `Error(Units.UnitError.NegativeValue)` for negative durations and zero vectors for zero durations.
- `Work2`, `Work3`, `TorqueZ2`, and `Torque3FromLeverAndForce` accumulate in `float128`. Exact cancellation returns zero; overflow returns `Error(Units.UnitError.OutOfRange)`.
- Direct vector methods (`Add`, `Subtract`, `Negate`, `Scale`, `Translate`, `Magnitude`, `Speed`, `DistanceTo`, `Rotate`, `Apply*`, `Compose`, and `Inverse`) use checked `float64` arithmetic without `result`. They raise runtime diagnostic `FP5101` on overflow or non-finite results. See [finite real arithmetic](../math.md).

## Frame transforms and normalization

- `FrameTransform2.ApplyPosition` and `FrameTransform3.ApplyPosition` rotate the point around the origin, then add `OriginOffset`.
- `ApplyDisplacement`, `ApplyVelocity`, `ApplyAcceleration`, `ApplyForce`, `ApplyTorque`, and `ApplyDirection` apply only the rotation. Origin translation leaves free vectors and directions unchanged.
- `Compose(Left, Right)` applies `Right` before `Left` for both rotations and frame transforms, normalizing the combined rotation to bound drift.
- `Inverse` returns the reverse rigid transform so that composing a transform with its inverse recovers the identity.
- Normalization returns `None` for zero inputs in `Direction2.FromComponents`, `Direction2.FromVector`, `Direction3.FromComponents`, `Direction3.FromVector`, vector `.Direction()`, and `Rotation3.FromQuaternion`.

## Source

- [Physical vectors library](../../../../src/fpas/std/units/vectors.fpas)
- [Planar 2D physical vectors](../../../../src/fpas/std/units/vectors/planar.fpas)
- [Spatial 3D physical vectors](../../../../src/fpas/std/units/vectors/spatial.fpas)
- [Physical vector unit tests](../../../../tests/fpas/std/units/vectors.fpas)
- [Compile-time type checks](../../../../tests/native/units/typechecks.fpas)
- [Physical vectors example](../../../../examples/std/units/vectors.fpas)
- [Physical vectors benchmark](../../../../benchmarks/std/units/vectors.fpas)

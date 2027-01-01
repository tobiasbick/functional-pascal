# Std.Astronomy

Import `Std.Astronomy` as `Astro`.
The unit provides astronomical time scales, two-part Julian Dates, celestial reference frames, spherical directions, and elliptic two-body orbit propagation over [`Std.Units`](units.md), [`Std.Units.Vectors`](units/vectors.md), and [`Std.Math.DifferentialEquations`](math/differentialequations.md).
`Std.Astronomy` operates offline with no network access, ephemeris file downloads, or device dependencies.

```pascal run
program AstronomyPageDemo;

uses Std.Astronomy as Astro;
uses Std.Console as Console;
uses Std.Math as Math;
uses Std.Units as Units;
uses Std.Units.Vectors as Vec;

begin
  const J2000Utc: Astro.Epoch := Astro.FromGregorian(
    2000,
    1,
    1,
    11,
    58,
    55.816,
    Astro.TimeScale.Utc
  ).Unwrap();
  const J2000Tt: Astro.Epoch := Astro.ToTt(J2000Utc).Unwrap();
  const AfterTable: Astro.Epoch := Astro.FromGregorian(
    2027,
    6,
    28,
    0,
    0,
    0.0,
    Astro.TimeScale.Utc
  ).Unwrap();
  const Expired: boolean := case Astro.LeapSecondsAtUtc(AfterTable) of
    when Error(Astro.AstronomyError.LeapSecondTableExpired(_)): true;
    when Error(_), Ok(_): false;
  end case;

  const SofaUt1: Astro.Epoch := Astro.Epoch.FromJulianDate(
    2400000.5,
    54388.0,
    Astro.TimeScale.Ut1
  ).Unwrap();
  const Era: Units.Angle := Astro.EarthRotationAngle(SofaUt1).Unwrap();
  const NorthPole: Astro.SphericalPosition := Astro.CartesianToSpherical(
    Vec.Position3.FromMeters(0.0, 0.0, Astro.AstronomicalUnitMeters),
    Astro.CelestialFrame.IcrsEquatorialJ2000
  ).Unwrap();
  const IsPole: boolean := NorthPole.Direction is Astro.DirectionResult.Pole(_);

  const RadiusM: float64 := 6778137.0;
  const SpeedMps: float64 := Math.Sqrt(Astro.EarthGravitationalParameter / RadiusM);
  const Leo: Astro.CartesianState := Astro.CartesianState(
    Position := Vec.Position3.FromMeters(RadiusM, 0.0, 0.0),
    Velocity := Vec.Velocity3.FromMetersPerSecond(0.0, SpeedMps, 0.0),
    Frame := Astro.CelestialFrame.IcrsEquatorialJ2000,
    AtEpoch := J2000Tt
  );
  const Period: float64 := Astro.OrbitalPeriodSeconds(
    Units.Length.FromMeters(RadiusM),
    Astro.EarthGravitationalParameter
  ).Unwrap();
  const Full: Astro.CartesianState := Astro.PropagateKepler(
    Leo,
    Period,
    Astro.EarthGravitationalParameter
  ).Unwrap();
  const Dx: float64 := Full.Position.X().ToMeters() - RadiusM;
  const Dy: float64 := Full.Position.Y().ToMeters();
  const ClosureM: float64 := Math.Sqrt(Dx * Dx + Dy * Dy);

  Console.WriteLn($'j2000_tt={J2000Tt.JulianDate():F6} table_expired={Expired}');
  Console.WriteLn($'era00_rad={Era.ToRadians():F12} north_is_pole={IsPole}');
  Console.WriteLn($'leo_period={Period:F3} s closure={ClosureM:E3} m');
end;

end program;

```

```text stdout
j2000_tt=2451545.000000 table_expired=true
era00_rad=0.402283724003 north_is_pole=true
leo_period=5553.624 s closure=1.373E-8 m
```

## Epochs and time scales

`Epoch` stores a two-part Julian Date (`Jd1 + Jd2`) with an explicit `TimeScale` tag.
Keeping `Jd1` and `Jd2` separate preserves sub-millisecond precision across modern epochs.
The unit defines five `TimeScale` variants:

- `TimeScale.Utc`: Coordinated Universal Time, stepped by IERS leap seconds.
- `TimeScale.Tai`: International Atomic Time, a continuous atomic scale.
- `TimeScale.Tt`: Terrestrial Time, defined as `TAI + 32.184` SI seconds (`TtMinusTaiSeconds`).
- `TimeScale.Ut1`: Universal Time 1, tied to Earth's rotation angle.
- `TimeScale.Tdb` identifies barycentric dynamical time in [external ephemerides](astronomy/data.md).
  Supply the TDB epoch explicitly. Conversion to TAI, TT or UTC requires an external model and returns `IncompatibleTimeScale`.

Use `Epoch.J2000Tt()` for `JD 2451545.0 TT`.
Use `FromGregorian(Year, Month, Day, Hour, Minute, Second, Scale)` to convert validated calendar dates into `Epoch`.
`Epoch.DaysSinceJ2000()` and `Epoch.JulianCenturiesSinceJ2000()` measure offsets on the epoch's own scale.
`DifferenceSeconds(Later, Earlier)` requires matching time scales and returns `IncompatibleTimeScale` otherwise.

### Leap-second table and validity interval

`Std.Astronomy` embeds the 28-entry IERS Bulletin C table labeled by `LeapSecondTableEdition`.
The table is valid on the half-open UTC interval `[1972-01-01T00:00:00, 2027-06-28T00:00:00)` (`LeapSecondValidStartJd` to `LeapSecondValidEndJd`).
`LeapSecondsAtUtc` and UTC conversions check these bounds instead of extrapolating outside the table.

- Epochs before `LeapSecondValidStartJd` return `EpochBeforeValidityRange(JulianDate)`.
- Epochs at or after `LeapSecondValidEndJd` return `LeapSecondTableExpired(JulianDate)`.

### Unix time and dynamical time

`FromUnixInstant` and `ToUnixInstant` convert strictly between [`Std.Time.Instant`](time.md) and `TimeScale.Utc`.
`ToUnixInstant` rejects `Tai`, `Tt`, and `Ut1` with `IncompatibleTimeScale`.
Orbital propagation routines require `TimeScale.Tt` or `TimeScale.Tdb` so uniform dynamical equations stay separate from host Unix UTC timestamps.

### UT1 and Earth Rotation Angle

`ToTai`, `ToTt`, and `ToUtc` reject `TimeScale.Ut1` with `IncompatibleTimeScale`.
Converting UTC to UT1 requires an explicit `Ut1MinusUtcSeconds` value from the caller.
`ToUt1(UtcEpoch, Ut1MinusUtcSeconds)` requires a finite offset with `|Ut1MinusUtcSeconds| <= 0.9` s; otherwise it returns `InvalidUt1Offset`.
`EarthRotationAngle(Ut1Epoch)` computes the IAU 2000 Earth Rotation Angle (`iauEra00`) in `[0, 2*pi)` radians and requires `TimeScale.Ut1`.

## Celestial frames and spherical directions

`CelestialFrame` tags positions, spherical coordinates, and Cartesian state vectors:

| Variant | Definition |
| --- | --- |
| `IcrsEquatorialJ2000` | International Celestial Reference System equatorial frame at J2000.0 |
| `EclipticJ2000` | Mean ecliptic and equinox frame at J2000.0 |
| `TerrestrialIntermediate` | Earth-fixed Terrestrial Intermediate frame aligned with CIO/TIO |

`EquatorialToEclipticPosition`, `EclipticToEquatorialPosition`, `EquatorialToEclipticState`, and `EclipticToEquatorialState` rotate around `+X` using the IAU 2006 obliquity `ObliquityJ2000Arcseconds` (`84381.406"`).
The state-vector rotations reject mismatched input frames with `FrameMismatch`.
`EquatorialToTerrestrialPosition` and `TerrestrialToEquatorialPosition` rotate around `+Z` by the Earth Rotation Angle and require `TimeScale.Ut1`.

`CartesianToSpherical` matches IAU SOFA `iauC2s` and returns `SphericalPosition` with a `DirectionResult` field:

- `DirectionResult.Defined(Longitude, Latitude)`: longitude in `[0°, 360°)` and latitude in `(-90°, 90°)`.
- `DirectionResult.Pole(Latitude)`: polar direction (`+90°` or `-90°`) where longitude is undefined.
- `DirectionResult.Origin`: zero-radius origin where direction is undefined.

`SphericalToCartesian` matches IAU SOFA `iauS2c` and rejects negative radii or nonzero radii paired with `DirectionResult.Origin`.
`NormalizeAngleDegrees` wraps finite degree values into `[0.0, 360.0)` and maps `360.0` and `-0.0` to `0.0`.

## Two-body orbit propagation

`Std.Astronomy` exports `AstronomicalUnitMeters` (`149597870700.0`), `JulianDaySeconds` (`86400.0`), `SolarGravitationalParameter` (`1.3271244e20 m^3/s^2`), and `EarthGravitationalParameter` (`3.986004418e14 m^3/s^2`).
All propagation routines accept `CartesianState` tagged with `TimeScale.Tt` or `TimeScale.Tdb` and a strictly positive `GravitationalParameter`.

| Routine | Method | Return value |
| --- | --- | --- |
| `OrbitalPeriodSeconds(SemiMajorAxis, Mu)` | Elliptic period `Tau * a * sqrt(a / Mu)` | `result of (float64, AstronomyError)` |
| `SpecificOrbitalEnergy(State, Mu)` | `0.5 * v^2 - Mu / r` in `m^2/s^2` | `result of (float64, AstronomyError)` |
| `SolveKeplerEquation(M, e)` | Bracketed Danby/Newton solver for `0 <= e < 1` | `result of (float64, AstronomyError)` |
| `StateFromElements(Elements, Epoch, Frame, Mu)` | Elliptic elements to `CartesianState` | `result of (CartesianState, AstronomyError)` |
| `ElementsFromState(State, Mu)` | `CartesianState` to elliptic elements | `result of (KeplerElements, AstronomyError)` |
| `PropagateKepler(Initial, ElapsedSeconds, Mu)` | Analytic Keplerian propagation | `result of (CartesianState, AstronomyError)` |
| `PropagateRk4(Initial, ElapsedSeconds, Mu, Steps)` | Fixed-step classical RK4 | `result of (PropagationResult, AstronomyError)` |
| `PropagateRk45(Initial, ElapsedSeconds, Mu, RelTol, AbsTol, MaxSteps)` | Adaptive Dormand-Prince RK45 | `result of (PropagationResult, AstronomyError)` |

`PropagateRk4` and `PropagateRk45` reuse `Std.Math.DifferentialEquations` and return `PropagationResult` with `FinalState`, `InitialSpecificEnergy`, `FinalSpecificEnergy`, `RelativeEnergyDrift`, `Steps`, and `Evaluations`.

### Numerical error and model assumptions

Keep solver discretization error separate from physical model assumptions:

- Numerical error measures how closely `PropagateRk4` or `PropagateRk45` agrees with `PropagateKepler` and conserves specific orbital energy for the same two-body equations.
- Model assumptions limit real-world accuracy: all propagators model point-mass Newtonian two-body gravity only.
- Planetary perturbations, solar radiation pressure, atmospheric drag, non-spherical gravity harmonics, relativity, and Earth–Moon separation are not modeled.

## Errors

All fallible `Std.Astronomy` routines return `result of (T, AstronomyError)`.

| `AstronomyError` variant | Meaning |
| --- | --- |
| `InvalidDate` | Calendar date, hour, minute, or second was outside its valid domain |
| `EpochBeforeValidityRange(JulianDate)` | Epoch falls before `LeapSecondValidStartJd` |
| `LeapSecondTableExpired(JulianDate)` | Epoch falls at or after `LeapSecondValidEndJd` |
| `IncompatibleTimeScale(Expected, Actual)` | Operation received an epoch on the wrong `TimeScale` |
| `InvalidUt1Offset(Seconds)` | `UT1 - UTC` offset was non-finite or exceeded `0.9` s in magnitude |
| `FrameMismatch(First, Second)` | Input state used a different `CelestialFrame` than required |
| `EpochMismatch` | Two states used different epochs when matching epochs were required |
| `InvalidGravitationalParameter` | `GravitationalParameter` was non-finite or not strictly positive |
| `NonPositiveStepCount` | RK4 `Steps` or RK45 `MaxSteps` was zero or negative |
| `InvalidTolerance` | RK45 tolerance was non-finite or not strictly positive |
| `SingularOrbit(Detail)` | Semi-major axis, radius, or angular momentum was degenerate |
| `UnboundOrbit(Eccentricity)` | Eccentricity was `>= 1` or energy was nonnegative |
| `ConvergenceFailed` | Iterative Kepler or adaptive ODE solver failed to converge |
| `OutOfRange` | Input or computed numeric value was non-finite or out of range |

See the [orbit ephemeris example](../../../examples/std/astronomy/orbit_ephemeris.fpas) for J2000.0 UTC-to-TT conversion, SOFA `iauEra00`, Standish/JPL Earth–Moon Barycenter propagation, and circular LEO closure checks.

Use the [external data guide](astronomy/data.md) for IERS tables, precession and nutation, and SPK files.

## Source

- [Astronomy model](../../../src/fpas/std/astronomy/model.fpas)
- [Time scales](../../../src/fpas/std/astronomy/timescales.fpas)
- [Celestial frames](../../../src/fpas/std/astronomy/frames.fpas)
- [Orbit propagation](../../../src/fpas/std/astronomy/orbit.fpas)
- [Public facade](../../../src/fpas/std/astronomy.fpas)
- [Time scale and frame tests](../../../tests/fpas/std/astronomy/timescales_frames.fpas)
- [Orbit unit tests](../../../tests/fpas/std/astronomy/orbit.fpas)
- [Native astronomy tests](../../../tests/native/units/astronomy.fpas)
- [Orbit ephemeris example](../../../examples/std/astronomy/orbit_ephemeris.fpas)
- [Astronomy benchmark](../../../benchmarks/std/astronomy/astronomy.fpas)

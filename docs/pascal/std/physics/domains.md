# Std.Physics domain units

These five units cover thermodynamics, electricity, fluids, optics, and acoustics over [`Std.Units`](../units.md).
All five re-export `PhysicsError` from the private `Std.Physics.Model` unit.
See [`Std.Physics`](../physics.md) for constants, mechanics, gravity, and the shared error table.

```pascal run
program PhysicsDomainsDemo;

uses Std.Console as Console;
uses Std.Physics.Acoustics as Acoustics;
uses Std.Physics.Electricity as Electricity;
uses Std.Physics.Fluids as Fluids;
uses Std.Physics.Optics as Optics;
uses Std.Physics.Thermodynamics as Thermo;
uses Std.Units as Units;

begin
  const Pressure: Units.Pressure := Thermo.IdealGasPressure(
    Units.AmountOfSubstance.FromMoles(1.0),
    Units.Temperature.FromCelsius(20.0).Unwrap(),
    Units.Volume.FromCubicMeters(0.025)
  ).Unwrap();
  const Shorted: Units.Resistance := Electricity.ParallelResistance(
    [Units.Resistance.FromOhms(100.0), Units.Resistance.Zero()]
  ).Unwrap();
  const Gauge: Units.Pressure := Fluids.HydrostaticGaugePressure(
    Units.Density.FromKilogramsPerCubicMeter(1000.0),
    Units.Acceleration.FromMetersPerSecondSquared(9.80665),
    Units.Length.FromMeters(10.0)
  ).Unwrap();
  const Ray: Optics.RefractionResult := Optics.SnellRefraction(
    Units.Angle.FromDegrees(60.0).Unwrap(),
    1.5,
    1.0
  ).Unwrap();
  const IsTir: boolean := Ray is Optics.RefractionResult.TotalInternalReflection;
  const Sound: Units.Speed := Acoustics.IdealGasSoundSpeed(
    1.4,
    Units.MolarMass.FromGramsPerMole(28.9647).Unwrap(),
    Units.Temperature.FromCelsius(20.0).Unwrap()
  ).Unwrap();
  const Heard: Units.Frequency := Acoustics.DopplerObservedFrequency(
    Units.Frequency.FromHertz(440.0),
    Sound,
    Units.Speed.Zero(),
    Units.Speed.FromMetersPerSecond(30.0)
  ).Unwrap();

  Console.WriteLn($"P={Pressure.ToPascals():F1} Pa R_par={Shorted.ToOhms():F1} Ohm");
  Console.WriteLn($"gauge={Gauge.ToPascals():F1} Pa tir={IsTir}");
  Console.WriteLn($"c={Sound.ToMetersPerSecond():F2} m/s f_obs={Heard.ToHertz():F2} Hz");
end;

end program;

```

```text stdout
P=97495.4 Pa R_par=0.0 Ohm
gauge=98066.5 Pa tir=true
c=343.23 m/s f_obs=482.14 Hz
```

## Std.Physics.Thermodynamics

Import `Std.Physics.Thermodynamics` as `Thermo`.
Ideal-gas routines assume a classical ideal gas with molar gas constant `R` from `Std.Physics.Constants`.
Conduction assumes steady 1D heat flow across a uniform slab.

| Routine | Formula and temperature type |
| --- | --- |
| `SensibleHeat` | `Q = m * c * dT`, takes `Units.TemperatureDifference` |
| `IdealGasPressure` | `P = n * R * T / V`, takes absolute `Units.Temperature` (kelvin) |
| `IdealGasVolume` | `V = n * R * T / P`, takes absolute `Units.Temperature` (kelvin) |
| `IdealGasTemperature` | `T = P * V / (n * R)`, returns absolute `Units.Temperature` (kelvin) |
| `ConstantVolumePressureRatio` | `P2 / P1 = T2 / T1`, takes absolute `Units.Temperature` (kelvin) |
| `SteadyConductionHeatRate` | `P = k * A * dT / L`, takes `Units.TemperatureDifference` |

- Always pass absolute `Units.Temperature` to ideal-gas equations and pressure ratios so Celsius and Fahrenheit offsets apply before conversion to kelvin.
- Always pass `Units.TemperatureDifference` to heat transfer and conduction formulas so offsets do not apply.
- Positive `SpecificHeatJPerKgK`, `ThermalConductivityWPerMK`, `CrossSection`, `Thickness`, `ContainerVolume`, `GasPressure`, and `Amount` are required where they appear as divisors or material properties.
- `ConstantVolumePressureRatio` rejects `InitialTemperature = 0 K` with `PhysicsError.ZeroDivisor`.

## Std.Physics.Electricity

Import `Std.Physics.Electricity` as `Electricity`.
Routines model ideal lumped DC resistive elements with `float128` intermediates.

| Routine | Formula |
| --- | --- |
| `OhmVoltage`, `OhmCurrent`, `OhmResistance` | `V = I * R`, `I = V / R`, `R = V / I` |
| `PowerFromVoltageAndCurrent` | `P = V * I` |
| `PowerFromCurrentAndResistance` | `P = I² * R` |
| `PowerFromVoltageAndResistance` | `P = V² / R` |
| `SeriesResistance` | `sum(R_i)` for a nonempty array |
| `ParallelResistance` | `1 / sum(1 / R_i)` for a nonempty array |
| `VoltageDivider` | `V_out = V_in * Lower / (Upper + Lower)` (unloaded) |

- `OhmCurrent` and `PowerFromVoltageAndResistance` reject `Load = 0 Ohm` with `PhysicsError.ZeroDivisor`.
- `SeriesResistance` and `ParallelResistance` reject empty arrays with `PhysicsError.EmptyInput`.
- In `ParallelResistance`, any branch with `0 Ohm` represents an ideal short circuit and returns `Ok(Units.Resistance.Zero())`.
- `VoltageDivider` assumes no load current at the output node and rejects `Upper + Lower = 0 Ohm` with `PhysicsError.ZeroDivisor`.

## Std.Physics.Fluids

Import `Std.Physics.Fluids` as `Fluids`.
Routines assume an incompressible, steady, uniform-density fluid with explicit gravitational acceleration `Gravity`.

| Routine | Formula and pressure convention |
| --- | --- |
| `HydrostaticGaugePressure` | `P_gauge = rho * g * h` (relative to free surface) |
| `HydrostaticAbsolutePressure` | `P_abs = P_surface + rho * g * h` (includes surface pressure) |
| `BuoyantForce` | `F_b = rho * V * g` |
| `VolumeFlowRateCubicMetersPerSecond` | `Q = A * v` in `m³/s` |
| `ContinuitySpeed` | `v2 = v1 * A1 / A2` |

- Gauge pressure excludes ambient surface pressure and returns `0 Pa` at `Depth = 0`.
- Absolute pressure adds `SurfacePressure` and returns `SurfacePressure` at `Depth = 0`.
- Negative `Depth`, `DisplacedVolume`, or `Gravity` returns `PhysicsError.NegativeValue`.
- Nonpositive `CrossSection`, `FirstArea`, or `SecondArea` returns `PhysicsError.NonPositiveValue`.

## Std.Physics.Optics

Import `Std.Physics.Optics` as `Optics`.
Reflection and refraction routines measure every angle from the surface normal inside `[0, pi/2]`.
Thin-lens routines use the Gaussian real-is-positive sign convention (`1 / f = 1 / d_o + 1 / d_i`, `m = -d_i / d_o`).

| Routine | Behavior |
| --- | --- |
| `ReflectedAngle` | Returns `IncidentAngle` when inside `[0, pi/2]` |
| `SnellRefraction` | Returns `RefractionResult.Refracted(Angle)` or `RefractionResult.TotalInternalReflection` |
| `CriticalAngle` | Returns `Some(Angle)` when `FirstIndex > SecondIndex`, else `None` |
| `ThinLensImageDistance` | Returns `d_i` from `FocalLength` and `ObjectDistance` |
| `ThinLensMagnification` | Returns lateral magnification `-d_i / d_o` |

- Refractive indices must be strictly positive, or the routine returns `PhysicsError.NonPositiveValue`.
- Incident angles outside `[0, pi/2]` return `PhysicsError.OutOfDomain`.
- When `(FirstIndex / SecondIndex) * sin(theta_i) > 1.0`, `SnellRefraction` returns `RefractionResult.TotalInternalReflection` with no transmitted ray.
- `ThinLensImageDistance` returns `PhysicsError.ZeroDivisor` when `FocalLength` or `ObjectDistance` is zero, and `PhysicsError.OutOfDomain` when `ObjectDistance = FocalLength` (image at infinity).

## Std.Physics.Acoustics

Import `Std.Physics.Acoustics` as `Acoustics`.
Wave routines use exact parameter names `Speed`, `Frequency`, and `Length` (representing wavelength).

| Routine | Formula |
| --- | --- |
| `Wavelength(Speed, Frequency)` | `lambda = Speed / Frequency` |
| `WaveFrequency(Speed, Length)` | `f = Speed / Length` |
| `WaveSpeed(Frequency, Length)` | `c = Frequency * Length` |
| `IdealGasSoundSpeed(AdiabaticIndex, MolarMass, AbsoluteTemperature)` | `c = sqrt(gamma * R * T / M)` |
| `DopplerObservedFrequency(EmittedFrequency, SoundSpeed, ObserverTowardSource, SourceTowardObserver)` | `f_obs = f_emit * (c + v_obs) / (c - v_src)` |

- For dry air near standard composition, pass `AdiabaticIndex := 1.4` and `MolarMass := Units.MolarMass.FromGramsPerMole(28.9647).Unwrap()`.
- `IdealGasSoundSpeed` requires absolute `Units.Temperature` (kelvin) and positive `AdiabaticIndex` and `MolarMass`.
- `DopplerObservedFrequency` uses the non-relativistic classical acoustic model in a stationary medium.
- Positive `ObserverTowardSource` means the observer moves toward the source (raises observed frequency).
- Positive `SourceTowardObserver` means the source moves toward the observer (raises observed frequency).
- `SourceTowardObserver >= SoundSpeed` or `SoundSpeed + ObserverTowardSource <= 0` returns `PhysicsError.OutOfDomain`.

## Source

- [Thermodynamics](../../../../src/fpas/std/physics/thermodynamics.fpas)
- [Electricity](../../../../src/fpas/std/physics/electricity.fpas)
- [Fluids](../../../../src/fpas/std/physics/fluids.fpas)
- [Optics](../../../../src/fpas/std/physics/optics.fpas)
- [Acoustics](../../../../src/fpas/std/physics/acoustics.fpas)
- [Domain physics tests](../../../../tests/fpas/std/physics/domains.fpas)

# Std.Units

Import `Std.Units` as `Units`.
`Std.Units` provides strongly typed physical quantities, exact unit conversions, and cross-quantity relation routines.
Use [`Std.Units.Text`](units/text.md) to parse, format, and canonically serialize quantities in `<number> <symbol>` text.
Use [`Std.Units.Vectors`](units/vectors.md) for typed 2D and 3D physical positions, free vectors, rotations, and rigid frame transforms.

```pascal run
program UnitsDemo;

uses Std.Console as Console;
uses Std.Text.Format as Format;
uses Std.Units as Units;
uses Std.Units.Text as Text;

begin
  const Distance: Units.Length := Units.Length.FromKilometers(5.0).Unwrap();
  const Elapsed: Units.Duration := Units.DurationFromSeconds(1200);
  const Speed: Units.Speed := Units.TravelSpeed(Distance, Elapsed).Unwrap();
  const SpeedLabel: string := Text.FormatSpeed(
    Speed,
    Units.SpeedUnit.KilometersPerHour,
    Format.RealStyle.Fixed(1)
  ).Unwrap();

  const StartTemp: Units.Temperature := Units.Temperature.FromCelsius(0.0).Unwrap();
  const Step: Units.TemperatureDifference := Units.TemperatureDifference.FromUnit(
    10.0,
    Units.TemperatureUnit.Celsius
  ).Unwrap();
  const Warmed: Units.Temperature := StartTemp.AddDifference(Step).Unwrap();

  const Applied: Units.Force := Units.Force.FromNewtons(25.0);
  const Arm: Units.Length := Units.Length.FromMeters(2.0);
  const Work: Units.Energy := Units.WorkFromForceAndDistance(Applied, Arm).Unwrap();
  const Turning: Units.Torque := Units.TorqueFromLeverAndForce(Arm, Applied).Unwrap();

  Console.WriteLn($"speed = {SpeedLabel}");
  Console.WriteLn($"temperature = {Text.SerializeTemperature(Warmed)}");
  Console.WriteLn(
    $"work = {Text.SerializeEnergy(Work)}, torque = {Text.SerializeTorque(Turning)}"
  );
end;

end program;

```

```text stdout
speed = 15.0 km/h
temperature = 283.15 K
work = 50 J, torque = 50 N·m
```

## SI base quantities

Each quantity is a nominal `record` or alias. The compiler rejects mismatched quantity types at build time.
`Duration` aliases [`Std.Time.Duration`](time.md) directly so callers share elapsed times without conversion.
Signed `float64` quantities preserve `-0.0` in canonical constructors. Nonnegative `float64` quantities normalize `-0.0` to `+0.0`.
All conversions evaluate in `float128` with exact SI and NIST SP 811 factors before rounding to `float64`.

| Quantity | Canonical unit | Sign rule | Unit enum variants and exact definitions |
| --- | --- | --- | --- |
| `Length` | `m` (`float64`) | Signed | `Millimeter` (`1/1000 m`), `Centimeter` (`1/100 m`), `Meter` (`1 m`), `Kilometer` (`1000 m`), `Inch` (`127/5000 m`), `Foot` (`381/1250 m`), `Mile` (`201168/125 m`) |
| `Mass` | `kg` (`float64`) | Nonnegative | `Milligram` (`1/1000000 kg`), `Gram` (`1/1000 kg`), `Kilogram` (`1 kg`), `MetricTon` (`1000 kg`), `Pound` (`45359237/100000000 kg`) |
| `Duration` | `ns` (`int128`) | Signed | `Nanosecond` (`1 ns`), `Millisecond` (`1000000 ns`), `Second` (`1000000000 ns`), `Minute` (`60 s`), `Hour` (`3600 s`) |
| `ElectricCurrent` | `A` (`float64`) | Signed | `Microampere` (`1/1000000 A`), `Milliampere` (`1/1000 A`), `Ampere` (`1 A`) |
| `Temperature` | `K` (`float64`) | `>= 0 K` point | `Kelvin` (`K`), `Celsius` (`C + 273.15 K`), `Fahrenheit` (`(F + 459.67) * 5/9 K`) |
| `TemperatureDifference` | `K` (`float64`) | Signed interval | `Kelvin` (`1 K`), `Celsius` (`1 K`), `Fahrenheit` (`5/9 K`) |
| `AmountOfSubstance` | `mol` (`float64`) | Nonnegative | `Micromole` (`1/1000000 mol`), `Millimole` (`1/1000 mol`), `Mole` (`1 mol`) |
| `LuminousIntensity` | `cd` (`float64`) | Nonnegative | `Millicandela` (`1/1000 cd`), `Candela` (`1 cd`) |

### Duration helpers

- `DurationFromNanoseconds`, `DurationFromMinutes`, and `DurationFromHours` return `Error(UnitError.OutOfRange)` on `Std.Time.Duration` overflow.
- `DurationFromMilliseconds`, `DurationFromSeconds`, `DurationToNanoseconds`, `DurationToSeconds`, and `DurationToUnit` convert `Duration` values directly.

## Temperature points and intervals

`Temperature` models an absolute thermodynamic temperature point (`>= 0 K`).
`TemperatureDifference` models a signed temperature interval.
Offsets (`273.15` for Celsius and `459.67` for Fahrenheit) apply only to `Temperature`, never to `TemperatureDifference`.

- `Temperature.FromKelvin` requires `Kelvin >= 0.0`.
- `Temperature.TryFromKelvin`, `Temperature.FromCelsius`, `Temperature.FromFahrenheit`, and `Temperature.FromUnit` return `Error(UnitError.BelowAbsoluteZero)` below `0 K` (`-273.15 °C`, `-459.67 °F`).
- `Temperature` defines no `Add` method for two temperature points.
- `T.Difference(Ref)` returns `TemperatureDifference` equal to `T - Ref`.
- `T.AddDifference(Delta)` and `T.SubtractDifference(Delta)` shift a point by a `TemperatureDifference` and return `Error(UnitError.BelowAbsoluteZero)` or `Error(UnitError.OutOfRange)` on bounds failure.
- `TemperatureDifference` supports `Add`, `Subtract`, `Negate`, `Abs`, `Scale`, `Ratio`, and `Compare`.

## Derived quantities

Every derived quantity exposes `Zero`, canonical `From*`/`To*`, `FromUnit`/`ToUnit`, unit helpers, `Compare`, `Add`, `Scale`, and `Ratio`.
Signed quantities also expose `Subtract`, `Negate`, and `Abs`.
Nonnegative quantities expose `TryFrom*`, `TrySubtract`, and `TryScale` instead of signed subtraction.
`Energy` (`J`) and `Torque` (`N·m`) are distinct types even though both have dimension `N·m`.
`Angle` (`rad`) and `Cycles` (`cycle`) are distinct types.

### Geometry

| Quantity | Canonical unit | Sign rule | Unit enum variants and exact definitions |
| --- | --- | --- | --- |
| `Area` | `m²` (`float64`) | Signed | `SquareMillimeter` (`1/1000000 m²`), `SquareCentimeter` (`1/10000 m²`), `SquareMeter` (`1 m²`), `SquareKilometer` (`1000000 m²`) |
| `Volume` | `m³` (`float64`) | Signed | `CubicMillimeter` (`1/1000000000 m³`), `Milliliter` (`1/1000000 m³`), `CubicCentimeter` (`1/1000000 m³`), `Liter` (`1/1000 m³`), `CubicMeter` (`1 m³`) |
| `Angle` | `rad` (`float64`) | Signed | `Radian` (`1 rad`), `Degree` (`pi/180 rad` in `float128`), `Turn` (`2*pi rad` in `float128`) |
| `Cycles` | `cycle` (`float64`) | Nonnegative | `Cycle` (`1 cycle`) |

| Relation routine | Signature | Failure conditions |
| --- | --- | --- |
| `AreaFromLengths` | `(First: Length; Second: Length): result of (Area, UnitError)` | `OutOfRange` |
| `VolumeFromAreaAndLength` | `(Surface: Area; Height: Length): result of (Volume, UnitError)` | `OutOfRange` |

### Motion

| Quantity | Canonical unit | Sign rule | Unit enum variants and exact definitions |
| --- | --- | --- | --- |
| `Speed` | `m/s` (`float64`) | Signed | `MetersPerSecond` (`1 m/s`), `KilometersPerHour` (`5/18 m/s`) |
| `Acceleration` | `m/s²` (`float64`) | Signed | `MetersPerSecondSquared` (`1 m/s²`) |
| `Frequency` | `Hz` (`float64`) | Nonnegative | `Hertz` (`1 Hz`), `Kilohertz` (`1000 Hz`), `Megahertz` (`1000000 Hz`), `Gigahertz` (`1000000000 Hz`) |

| Relation routine | Signature | Failure conditions |
| --- | --- | --- |
| `TravelSpeed` / `Speed.FromTravel` | `(Distance: Length; Elapsed: Duration): result of (Speed, UnitError)` | `NonPositiveDuration`, `OutOfRange` |
| `TravelDistance` | `(Rate: Speed; Elapsed: Duration): result of (Length, UnitError)` | `NegativeValue`, `OutOfRange` |
| `AccelerationFromSpeedChange` | `(DeltaSpeed: Speed; Elapsed: Duration): result of (Acceleration, UnitError)` | `NonPositiveDuration`, `OutOfRange` |
| `SpeedChangeFromAcceleration` | `(Rate: Acceleration; Elapsed: Duration): result of (Speed, UnitError)` | `NegativeValue`, `OutOfRange` |
| `FrequencyFromCycles` | `(Count: Cycles; Elapsed: Duration): result of (Frequency, UnitError)` | `NonPositiveDuration`, `OutOfRange` |
| `FrequencyFromPeriod` | `(Period: Duration): result of (Frequency, UnitError)` | `NonPositiveDuration`, `OutOfRange` |

### Mechanics

| Quantity | Canonical unit | Sign rule | Unit enum variants and exact definitions |
| --- | --- | --- | --- |
| `Density` | `kg/m³` (`float64`) | Nonnegative | `KilogramsPerCubicMeter` (`1 kg/m³`), `GramsPerCubicCentimeter` (`1000 kg/m³`), `GramsPerLiter` (`1 kg/m³`) |
| `Force` | `N` (`float64`) | Signed | `Millinewton` (`1/1000 N`), `Newton` (`1 N`), `Kilonewton` (`1000 N`) |
| `Pressure` | `Pa` (`float64`) | Signed | `Pascal` (`1 Pa`), `Kilopascal` (`1000 Pa`), `Megapascal` (`1000000 Pa`), `Bar` (`100000 Pa`), `StandardAtmosphere` (`101325 Pa`) |
| `Energy` | `J` (`float64`) | Signed | `Millijoule` (`1/1000 J`), `Joule` (`1 J`), `Kilojoule` (`1000 J`), `Megajoule` (`1000000 J`), `WattHour` (`3600 J`), `KilowattHour` (`3600000 J`) |
| `Torque` | `N·m` (`float64`) | Signed | `NewtonMeter` (`1 N·m`) |
| `Power` | `W` (`float64`) | Signed | `Milliwatt` (`1/1000 W`), `Watt` (`1 W`), `Kilowatt` (`1000 W`), `Megawatt` (`1000000 W`) |

| Relation routine | Signature | Failure conditions |
| --- | --- | --- |
| `DensityFromMassAndVolume` | `(Matter: Mass; Space: Volume): result of (Density, UnitError)` | `ZeroDivisor`, `NegativeValue`, `OutOfRange` |
| `ForceFromMassAndAcceleration` | `(Matter: Mass; Rate: Acceleration): result of (Force, UnitError)` | `OutOfRange` |
| `PressureFromForceAndArea` | `(Load: Force; Surface: Area): result of (Pressure, UnitError)` | `ZeroDivisor`, `NegativeValue`, `OutOfRange` |
| `WorkFromForceAndDistance` | `(Applied: Force; Displacement: Length): result of (Energy, UnitError)` | `OutOfRange` |
| `TorqueFromLeverAndForce` | `(LeverArm: Length; PerpendicularForce: Force): result of (Torque, UnitError)` | `OutOfRange` |
| `PowerFromEnergyAndDuration` | `(Transferred: Energy; Elapsed: Duration): result of (Power, UnitError)` | `NonPositiveDuration`, `OutOfRange` |
| `EnergyFromPowerAndDuration` | `(Rate: Power; Elapsed: Duration): result of (Energy, UnitError)` | `NegativeValue`, `OutOfRange` |

### Electricity

| Quantity | Canonical unit | Sign rule | Unit enum variants and exact definitions |
| --- | --- | --- | --- |
| `ElectricCharge` | `C` (`float64`) | Signed | `Microcoulomb` (`1/1000000 C`), `Millicoulomb` (`1/1000 C`), `Coulomb` (`1 C`) |
| `Voltage` | `V` (`float64`) | Signed | `Millivolt` (`1/1000 V`), `Volt` (`1 V`), `Kilovolt` (`1000 V`) |
| `Resistance` | `Ω` (`float64`) | Nonnegative | `Milliohm` (`1/1000 Ω`), `Ohm` (`1 Ω`), `Kiloohm` (`1000 Ω`), `Megaohm` (`1000000 Ω`) |
| `Capacitance` | `F` (`float64`) | Nonnegative | `Picofarad` (`1/1000000000000 F`), `Nanofarad` (`1/1000000000 F`), `Microfarad` (`1/1000000 F`), `Millifarad` (`1/1000 F`), `Farad` (`1 F`) |

| Relation routine | Signature | Failure conditions |
| --- | --- | --- |
| `ChargeFromCurrentAndDuration` | `(Current: ElectricCurrent; Elapsed: Duration): result of (ElectricCharge, UnitError)` | `NegativeValue`, `OutOfRange` |
| `CurrentFromChargeAndDuration` | `(Stored: ElectricCharge; Elapsed: Duration): result of (ElectricCurrent, UnitError)` | `NonPositiveDuration`, `OutOfRange` |
| `VoltageFromCurrentAndResistance` | `(Current: ElectricCurrent; Load: Resistance): result of (Voltage, UnitError)` | `OutOfRange` |
| `ResistanceFromVoltageAndCurrent` | `(Potential: Voltage; Current: ElectricCurrent): result of (Resistance, UnitError)` | `ZeroDivisor`, `NegativeValue`, `OutOfRange` |
| `CapacitanceFromChargeAndVoltage` | `(Stored: ElectricCharge; Potential: Voltage): result of (Capacitance, UnitError)` | `ZeroDivisor`, `NegativeValue`, `OutOfRange` |
| `ElectricPower` | `(Potential: Voltage; Current: ElectricCurrent): result of (Power, UnitError)` | `OutOfRange` |

### Chemistry

| Quantity | Canonical unit | Sign rule | Unit enum variants and exact definitions |
| --- | --- | --- | --- |
| `MolarMass` | `kg/mol` (`float64`) | Nonnegative | `KilogramsPerMole` (`1 kg/mol`), `GramsPerMole` (`1/1000 kg/mol`) |
| `AmountConcentration` | `mol/m³` (`float64`) | Nonnegative | `MolesPerCubicMeter` (`1 mol/m³`), `MolesPerLiter` (`1000 mol/m³`), `MillimolesPerLiter` (`1 mol/m³`) |
| `MassConcentration` | `kg/m³` (`float64`) | Nonnegative | `KilogramsPerCubicMeter` (`1 kg/m³`), `GramsPerLiter` (`1 kg/m³`), `MilligramsPerLiter` (`1/1000 kg/m³`) |

| Relation routine | Signature | Failure conditions |
| --- | --- | --- |
| `MolarMassFromMassAndAmount` | `(SampleMass: Mass; Amount: AmountOfSubstance): result of (MolarMass, UnitError)` | `ZeroDivisor`, `OutOfRange` |
| `AmountConcentrationFromAmountAndVolume` | `(Solute: AmountOfSubstance; SolutionVolume: Volume): result of (AmountConcentration, UnitError)` | `ZeroDivisor`, `NegativeValue`, `OutOfRange` |
| `MassConcentrationFromMassAndVolume` | `(SoluteMass: Mass; SolutionVolume: Volume): result of (MassConcentration, UnitError)` | `ZeroDivisor`, `NegativeValue`, `OutOfRange` |

## Errors and direct arithmetic

Checked conversions, `Ratio`, `TryFrom*`, `TrySubtract`, `TryScale`, temperature shifts, and relation routines return `result of (T, UnitError)`.

| `UnitError` variant | Meaning |
| --- | --- |
| `UnitError.OutOfRange` | A result exceeds finite `float64` or `Std.Time.Duration` bounds, or a nonzero `float64` result underflows to zero. |
| `UnitError.NegativeValue` | A nonnegative quantity, `TrySubtract`, `TryScale`, or relation routine received a negative value, factor, duration, or opposite-sign ratio. |
| `UnitError.BelowAbsoluteZero` | A `Temperature` construction or shift produced a value below `0 K`. |
| `UnitError.ZeroDivisor` | `Ratio` or a quotient relation routine received a zero divisor quantity. |
| `UnitError.NonPositiveDuration` | A rate calculation received a zero or negative duration. |

Direct methods (`Add`, `Subtract`, `Negate`, `Abs`, `Scale`, `Difference`, and `Compare`) return values without `result`.
These methods use checked `float64` arithmetic and raise runtime diagnostic `FP5101` on overflow or non-finite results.
Direct nonnegative constructors (`FromKilograms`, `FromKelvin`, and similar) and nonnegative `Scale` enforce contracts with `requires`.
See [finite real arithmetic](math.md) for `float64` limits and [`Std.Units.Text`](units/text.md) for parsing, formatting, and serialization.

## Source

- [Units library](../../../src/fpas/std/units.fpas)
- [Rational scaling helper](../../../src/fpas/std/units/scale.fpas)
- [SI base quantities](../../../src/fpas/std/units/base.fpas)
- [Temperature quantities](../../../src/fpas/std/units/temperature.fpas)
- [Geometry quantities](../../../src/fpas/std/units/geometry.fpas)
- [Motion quantities](../../../src/fpas/std/units/motion.fpas)
- [Mechanics quantities](../../../src/fpas/std/units/mechanics.fpas)
- [Electricity quantities](../../../src/fpas/std/units/electricity.fpas)
- [Chemistry quantities](../../../src/fpas/std/units/chemistry.fpas)
- [Quantity tests](../../../tests/fpas/std/units/quantities.fpas)
- [Temperature tests](../../../tests/fpas/std/units/temperature.fpas)
- [Derived quantity tests](../../../tests/fpas/std/units/derived.fpas)
- [Compile-time type checks](../../../tests/native/units/typechecks.fpas)
- [Trip speed example](../../../examples/std/units/trip.fpas)
- [Units benchmark](../../../benchmarks/std/units/units.fpas)

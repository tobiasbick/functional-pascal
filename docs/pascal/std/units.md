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

The compiler rejects mismatched quantity types.
Except for `Duration`, quantities store a canonical `float64` value.
Signed constructors preserve `-0.0`. Nonnegative constructors return `+0.0` for either zero.

The tables give the canonical unit and the factor for each unit enum variant.
Multiply by the factor to convert to the canonical unit. Divide to convert back.
Conversions use exact rational factors in `float128` before rounding to `float64`.
For example, `LengthUnit.Inch` represents exactly `127/5000` meter.
See [unit symbols](units/text.md#unit-symbols) for the corresponding text.

| Quantity | Unit | Sign | Variants and factors |
| --- | --- | --- | --- |
| `Length` | m | Signed | `Millimeter` 1/1000, `Centimeter` 1/100, `Meter` 1, `Kilometer` 1000, `Inch` 127/5000, `Foot` 381/1250, `Mile` 201168/125 |
| `Mass` | kg | Nonnegative | `Milligram` 10⁻⁶, `Gram` 10⁻³, `Kilogram` 1, `MetricTon` 1000, `Pound` 45359237/100000000 |
| `Duration` | ns | Signed | `Nanosecond` 1, `Millisecond` 10⁶, `Second` 10⁹, `Minute` 60 × 10⁹, `Hour` 3600 × 10⁹ |
| `ElectricCurrent` | A | Signed | `Microampere` 10⁻⁶, `Milliampere` 10⁻³, `Ampere` 1 |
| `Temperature` | K | Nonnegative | `Kelvin` K, `Celsius` C + 273.15, `Fahrenheit` (F + 459.67) × 5/9 |
| `TemperatureDifference` | K | Signed | `Kelvin` 1, `Celsius` 1, `Fahrenheit` 5/9 |
| `AmountOfSubstance` | mol | Nonnegative | `Micromole` 10⁻⁶, `Millimole` 10⁻³, `Mole` 1 |
| `LuminousIntensity` | cd | Nonnegative | `Millicandela` 10⁻³, `Candela` 1 |

### Duration helpers

`Duration` aliases [`Std.Time.Duration`](time.md). `DurationToNanoseconds` returns the exact signed `int128` count.
`DurationFromNanoseconds`, `DurationFromMinutes` and `DurationFromHours` return `Error(UnitError.OutOfRange)` on overflow.
`DurationFromMilliseconds`, `DurationFromSeconds`, `DurationToSeconds` and `DurationToUnit` return values directly.

## Temperature points and intervals

Only temperature points use offsets. An interval of 10 °C equals 10 K.
`Temperature.FromKelvin` requires a nonnegative argument.
`TryFromKelvin`, `FromCelsius`, `FromFahrenheit` and `FromUnit` return `BelowAbsoluteZero` below 0 K (−273.15 °C or −459.67 °F).

Use `T.Difference(Ref)` to subtract points and get a signed `TemperatureDifference`.
You cannot add two points. Use `T.AddDifference(Delta)` or `T.SubtractDifference(Delta)` to shift a point.
These operations can return `BelowAbsoluteZero` or `OutOfRange`.
Intervals support `Add`, `Subtract`, `Negate`, `Abs`, `Scale`, `Ratio` and `Compare`.

## Derived quantities

Each type provides `Zero`, `FromUnit`, `ToUnit`, unit-specific `From*` and `To*` methods, `Compare`, `Add`, `Scale` and `Ratio`.
Signed types also provide `Subtract`, `Negate` and `Abs`. Nonnegative types provide `TryFrom*`, `TrySubtract` and `TryScale`.
`Energy` and `Torque` are distinct types. So are `Angle` and `Cycles`.

Every relation below returns `result of (T, UnitError)` and can fail with `OutOfRange`.
The tables give the success type `T` and any additional errors. Arguments appear in call order.

### Geometry

| Quantity | Unit | Sign | Variants and factors |
| --- | --- | --- | --- |
| `Area` | m² | Signed | `SquareMillimeter` 10⁻⁶, `SquareCentimeter` 10⁻⁴, `SquareMeter` 1, `SquareKilometer` 10⁶ |
| `Volume` | m³ | Signed | `CubicMillimeter` 10⁻⁹, `Milliliter` and `CubicCentimeter` 10⁻⁶, `Liter` 10⁻³, `CubicMeter` 1 |
| `Angle` | rad | Signed | `Radian` 1, `Degree` π/180, `Turn` 2π, using `float128` for π |
| `Cycles` | cycle | Nonnegative | `Cycle` 1 |

`AreaFromLengths(First: Length; Second: Length)` gives `Area`.
`VolumeFromAreaAndLength(Surface: Area; Height: Length)` gives `Volume`.

### Motion

| Quantity | Unit | Sign | Variants and factors |
| --- | --- | --- | --- |
| `Speed` | m/s | Signed | `MetersPerSecond` 1, `KilometersPerHour` 5/18 |
| `Acceleration` | m/s² | Signed | `MetersPerSecondSquared` 1 |
| `Frequency` | Hz | Nonnegative | `Hertz` 1, `Kilohertz` 10³, `Megahertz` 10⁶, `Gigahertz` 10⁹ |

| Relation | T | Additional errors |
| --- | --- | --- |
| `TravelSpeed(Distance: Length; Elapsed: Duration)` or `Speed.FromTravel` | `Speed` | `NonPositiveDuration` |
| `TravelDistance(Rate: Speed; Elapsed: Duration)` | `Length` | `NegativeValue` |
| `AccelerationFromSpeedChange(DeltaSpeed: Speed; Elapsed: Duration)` | `Acceleration` | `NonPositiveDuration` |
| `SpeedChangeFromAcceleration(Rate: Acceleration; Elapsed: Duration)` | `Speed` | `NegativeValue` |
| `FrequencyFromCycles(Count: Cycles; Elapsed: Duration)` | `Frequency` | `NonPositiveDuration` |
| `FrequencyFromPeriod(Period: Duration)` | `Frequency` | `NonPositiveDuration` |

### Mechanics

| Quantity | Unit | Sign | Variants and factors |
| --- | --- | --- | --- |
| `Density` | kg/m³ | Nonnegative | `KilogramsPerCubicMeter` and `GramsPerLiter` 1, `GramsPerCubicCentimeter` 1000 |
| `Force` | N | Signed | `Millinewton` 10⁻³, `Newton` 1, `Kilonewton` 10³ |
| `Pressure` | Pa | Signed | `Pascal` 1, `Kilopascal` 10³, `Megapascal` 10⁶, `Bar` 10⁵, `StandardAtmosphere` 101325 |
| `Energy` | J | Signed | `Millijoule` 10⁻³, `Joule` 1, `Kilojoule` 10³, `Megajoule` 10⁶, `WattHour` 3600, `KilowattHour` 3600000 |
| `Torque` | N·m | Signed | `NewtonMeter` 1 |
| `Power` | W | Signed | `Milliwatt` 10⁻³, `Watt` 1, `Kilowatt` 10³, `Megawatt` 10⁶ |

| Relation | T | Additional errors |
| --- | --- | --- |
| `DensityFromMassAndVolume(Matter: Mass; Space: Volume)` | `Density` | `ZeroDivisor`, `NegativeValue` |
| `ForceFromMassAndAcceleration(Matter: Mass; Rate: Acceleration)` | `Force` | None |
| `PressureFromForceAndArea(Load: Force; Surface: Area)` | `Pressure` | `ZeroDivisor`, `NegativeValue` |
| `WorkFromForceAndDistance(Applied: Force; Displacement: Length)` | `Energy` | None |
| `TorqueFromLeverAndForce(LeverArm: Length; PerpendicularForce: Force)` | `Torque` | None |
| `PowerFromEnergyAndDuration(Transferred: Energy; Elapsed: Duration)` | `Power` | `NonPositiveDuration` |
| `EnergyFromPowerAndDuration(Rate: Power; Elapsed: Duration)` | `Energy` | `NegativeValue` |

### Electricity

| Quantity | Unit | Sign | Variants and factors |
| --- | --- | --- | --- |
| `ElectricCharge` | C | Signed | `Microcoulomb` 10⁻⁶, `Millicoulomb` 10⁻³, `Coulomb` 1 |
| `Voltage` | V | Signed | `Millivolt` 10⁻³, `Volt` 1, `Kilovolt` 10³ |
| `Resistance` | Ω | Nonnegative | `Milliohm` 10⁻³, `Ohm` 1, `Kiloohm` 10³, `Megaohm` 10⁶ |
| `Capacitance` | F | Nonnegative | `Picofarad` 10⁻¹², `Nanofarad` 10⁻⁹, `Microfarad` 10⁻⁶, `Millifarad` 10⁻³, `Farad` 1 |

| Relation | T | Additional errors |
| --- | --- | --- |
| `ChargeFromCurrentAndDuration(Current: ElectricCurrent; Elapsed: Duration)` | `ElectricCharge` | `NegativeValue` |
| `CurrentFromChargeAndDuration(Stored: ElectricCharge; Elapsed: Duration)` | `ElectricCurrent` | `NonPositiveDuration` |
| `VoltageFromCurrentAndResistance(Current: ElectricCurrent; Load: Resistance)` | `Voltage` | None |
| `ResistanceFromVoltageAndCurrent(Potential: Voltage; Current: ElectricCurrent)` | `Resistance` | `ZeroDivisor`, `NegativeValue` |
| `CapacitanceFromChargeAndVoltage(Stored: ElectricCharge; Potential: Voltage)` | `Capacitance` | `ZeroDivisor`, `NegativeValue` |
| `ElectricPower(Potential: Voltage; Current: ElectricCurrent)` | `Power` | None |

### Chemistry

| Quantity | Unit | Sign | Variants and factors |
| --- | --- | --- | --- |
| `MolarMass` | kg/mol | Nonnegative | `KilogramsPerMole` 1, `GramsPerMole` 10⁻³ |
| `AmountConcentration` | mol/m³ | Nonnegative | `MolesPerCubicMeter` and `MillimolesPerLiter` 1, `MolesPerLiter` 1000 |
| `MassConcentration` | kg/m³ | Nonnegative | `KilogramsPerCubicMeter` and `GramsPerLiter` 1, `MilligramsPerLiter` 10⁻³ |

| Relation | T | Additional errors |
| --- | --- | --- |
| `MolarMassFromMassAndAmount(SampleMass: Mass; Amount: AmountOfSubstance)` | `MolarMass` | `ZeroDivisor` |
| `AmountConcentrationFromAmountAndVolume(Solute: AmountOfSubstance; SolutionVolume: Volume)` | `AmountConcentration` | `ZeroDivisor`, `NegativeValue` |
| `MassConcentrationFromMassAndVolume(SoluteMass: Mass; SolutionVolume: Volume)` | `MassConcentration` | `ZeroDivisor`, `NegativeValue` |

## Errors and direct arithmetic

Checked conversions, `Ratio`, `TryFrom*`, `TrySubtract`, `TryScale`, temperature shifts and relations return `result of (T, UnitError)`.

| `UnitError` | Cause |
| --- | --- |
| `OutOfRange` | Overflow of the result type or underflow of a nonzero `float64` to zero |
| `NegativeValue` | A negative value, factor, duration or ratio where the operation requires a nonnegative quantity |
| `BelowAbsoluteZero` | A point below 0 K |
| `ZeroDivisor` | Division by zero |
| `NonPositiveDuration` | A time divisor of zero or less |

Direct methods such as `Add`, `Subtract`, `Scale`, `Negate`, `Abs`, `Difference` and `Compare` use [checked finite arithmetic](math.md).
Overflow or a nonfinite result raises `FP5101`.
Direct nonnegative constructors and `Scale` on nonnegative quantities enforce their bounds with `requires`.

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

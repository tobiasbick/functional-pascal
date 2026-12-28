# Std.Units.Text

Import `Std.Units.Text` as `Text` alongside [`Std.Units`](../units.md).
`Std.Units.Text` parses, formats, and canonically serializes physical quantities in `<number> <symbol>` text.

```pascal run
program UnitsTextDemo;

uses Std.Console as Console;
uses Std.Text.Format as Format;
uses Std.Units as Units;
uses Std.Units.Text as Text;

begin
  const StartTemp: Units.Temperature := Text.ParseTemperature('0 °C').Unwrap();
  const Delta: Units.TemperatureDifference := Text.ParseTemperatureDifference('10 °C').Unwrap();
  const Warmed: Units.Temperature := StartTemp.AddDifference(Delta).Unwrap();
  const WarmedF: string := Text.FormatTemperature(
    Warmed,
    Units.TemperatureUnit.Fahrenheit,
    Format.RealStyle.Fixed(1)
  ).Unwrap();

  const LowPower: Units.Power := Text.ParsePower('5 mW').Unwrap();
  const HighPower: Units.Power := Text.ParsePower('5 MW').Unwrap();
  const Patch: Units.Area := Text.ParseArea('250 cm²').Unwrap();
  const Exact: Units.Duration := Text.ParseDuration('9007199.254740993 s').Unwrap();

  Console.WriteLn($"{Text.SerializeTemperature(Warmed)} ({WarmedF})");
  Console.WriteLn($"{Text.SerializePower(LowPower)} vs {Text.SerializePower(HighPower)}");
  Console.WriteLn(Text.SerializeArea(Patch));
  Console.WriteLn(Text.SerializeDuration(Exact));
end;

end program;

```

```text stdout
283.15 K (50.0 °F)
0.005 W vs 5000000 W
0.025 m²
9007199254740993 ns
```

## Input grammar

- Input must match `<number> <symbol>` with one ASCII space between the number and the symbol.
- `<number>` uses the decimal real syntax from [`Std.Text.Parse`](../text/parse.md), including optional sign, fraction, and scientific exponent.
- Parsers reject empty strings, leading spaces, trailing spaces, tabs, line breaks, and repeated spaces.
- All unit symbols are case-sensitive. For example, `5 mW` parses as `0.005 W` and `5 MW` parses as `5000000 W`.

## Unit symbols

Every quantity type in `Std.Units` has matching `*Symbol`, `Parse*`, `Serialize*`, and `Format*` routines in `Std.Units.Text`.

| Quantity | Accepted symbols (case-sensitive) | Canonical `Serialize*` symbol |
| --- | --- | --- |
| `Length` | `mm`, `cm`, `m`, `km`, `in`, `ft`, `mi` | `m` |
| `Mass` | `mg`, `g`, `kg`, `t`, `lb` | `kg` |
| `Duration` | `ns`, `ms`, `s`, `min`, `h` | `ns` |
| `ElectricCurrent` | `µA`, `mA`, `A` | `A` |
| `Temperature` | `K`, `°C`, `°F` | `K` |
| `TemperatureDifference` | `K`, `°C`, `°F` | `K` |
| `AmountOfSubstance` | `µmol`, `mmol`, `mol` | `mol` |
| `LuminousIntensity` | `mcd`, `cd` | `cd` |
| `Area` | `mm²`, `cm²`, `m²`, `km²` | `m²` |
| `Volume` | `mm³`, `mL`, `cm³`, `L`, `m³` | `m³` |
| `Angle` | `rad`, `deg`, `°`, `turn` | `rad` (`AngleSymbol(Degree)` returns `deg`) |
| `Cycles` | `cycle` | `cycle` |
| `Speed` | `m/s`, `km/h` | `m/s` |
| `Acceleration` | `m/s²` | `m/s²` |
| `Frequency` | `Hz`, `kHz`, `MHz`, `GHz` | `Hz` |
| `Density` | `kg/m³`, `g/cm³`, `g/L` | `kg/m³` |
| `Force` | `mN`, `N`, `kN` | `N` |
| `Pressure` | `Pa`, `kPa`, `MPa`, `bar`, `atm` | `Pa` |
| `Energy` | `mJ`, `J`, `kJ`, `MJ`, `Wh`, `kWh` | `J` |
| `Torque` | `N·m` | `N·m` |
| `Power` | `mW`, `W`, `kW`, `MW` | `W` |
| `ElectricCharge` | `µC`, `mC`, `C` | `C` |
| `Voltage` | `mV`, `V`, `kV` | `V` |
| `Resistance` | `mΩ`, `Ω`, `kΩ`, `MΩ` | `Ω` |
| `Capacitance` | `pF`, `nF`, `µF`, `mF`, `F` | `F` |
| `MolarMass` | `kg/mol`, `g/mol` | `kg/mol` |
| `AmountConcentration` | `mol/m³`, `mol/L`, `mmol/L` | `mol/m³` |
| `MassConcentration` | `kg/m³`, `g/L`, `mg/L` | `kg/m³` |

### Shared symbols

The caller chooses the target quantity type by selecting the `Parse*` routine:

- `K`, `°C`, and `°F` are shared by `Temperature` and `TemperatureDifference`. `ParseTemperature` applies point offsets and rejects values below `0 K`. `ParseTemperatureDifference` treats inputs as signed intervals without offsets.
- `kg/m³` and `g/L` are shared by `Density` and `MassConcentration`. `ParseDensity` also accepts `g/cm³`, and `ParseMassConcentration` also accepts `mg/L`.
- `ParseAngle` accepts both `deg` and `°` for `AngleUnit.Degree`. `FormatAngle` and `AngleSymbol` write `deg`.

### Rejected ambiguous names

All parsers reject these ambiguous unit names with `UnitParseError.AmbiguousUnit`:

`ton`, `pound`, `oz`, `ounce`, `gal`, `gallon`, `mile`, `yr`, `year`, `mo`, `month`, `cal`, `calorie`, `btu`, `BTU`, `hp`, `horsepower`.

## Serialization and display formatting

| Routine family | Behavior |
| --- | --- |
| `Serialize*` (`float64` quantities) | Write the canonical stored value with [`Format.RealStyle.RoundTrip`](../text/format.md) and the canonical symbol without rescaling. |
| `SerializeDuration` | Write exact signed decimal integer nanoseconds as `<int128> ns`. Preserves adjacent counts above `2^53 ns`. |
| `Format*` (`float64` quantities) | Convert the quantity to the requested unit, format the result with `Format.RealStyle`, and append the symbol. Return `Error(UnitError.OutOfRange)` if conversion fails. |
| `FormatDuration` | Convert to the requested unit, apply `Format.RealStyle`, and append the symbol. Keep exact `<int128> ns` for `DurationUnit.Nanosecond` with `Format.RealStyle.RoundTrip`. |

- `Format*` applies display precision after unit conversion.
- `Parse*` accepts the canonical symbol without extra rescaling, so `Serialize*` output round-trips losslessly.

## Exact decimal duration parsing

`ParseDuration` scans decimal digits and scales them directly to signed integer nanoseconds without converting through `float64`.
Fractional nanoseconds round once to the nearest integer with ties-to-even.
For example, `'9007199.254740993 s'` parses as exact `9007199254740993 ns`.
If the rounded nanosecond count exceeds `Std.Time.Duration` bounds, `ParseDuration` returns `Error(UnitParseError.OutOfRange(0))`.

## Parse errors

Every `Parse*` routine returns `result of (T, UnitParseError)`.
Every `Offset` is a zero-based UTF-8 byte index into the input string.
Range failures without a tighter parser offset report `Offset := 0`.
The parser checks decimal syntax first, then the unit symbol, then the numeric range.
For example, `ParseLength('1e500 kg')` reports an incompatible unit before it tries to round the number.

| `UnitParseError` variant | Cause |
| --- | --- |
| `MalformedNumber(Offset, Message)` | Empty input, leading space, missing separating space, invalid decimal syntax, or digit limit exceeded. |
| `UnknownUnit(Offset, Symbol)` | Unrecognized symbol, empty symbol, or whitespace inside the symbol. |
| `IncompatibleQuantity(Offset, Symbol, Expected, Actual)` | Recognized symbol belonging to another quantity family, such as `'5 kg'` passed to `ParseLength`. |
| `AmbiguousUnit(Offset, Symbol)` | One of the rejected ambiguous unit names. |
| `OutOfRange(Offset)` | Numeric overflow, converted value outside canonical bounds, negative input for a nonnegative quantity, or temperature below `0 K`. |

## Source

- [Units text library](../../../../src/fpas/std/units/text.fpas)
- [Unit symbol registry](../../../../src/fpas/std/units/text/symbols.fpas)
- [Exact duration text helper](../../../../src/fpas/std/units/text/duration.fpas)
- [Units text tests](../../../../tests/fpas/std/units/text.fpas)

# Phase 1. Physical quantities and conversions

All Phase 1 quantities and text conversions (Sections 1.1 to 1.7) are implemented in [Std.Units](../../pascal/std/units.md) and [Std.Units.Text](../../pascal/std/units/text.md).
The implementation covers SI base units, absolute temperatures and temperature differences, geometry, motion, mechanics, electricity, chemistry, exact decimal duration parsing, and canonical serialization.
Linux paired measurements for [Phase 3.1](performance.md#31-scalar-quantities-in-phase-1) and Phases 2 to 12 remain open.
Use the [SI base units](https://www.bipm.org/en/measurement-units/si-base-units) as the reference for dimensions.

## 1.1 Model one type per quantity

Use [nominal records](../../pascal/language/types/records.md) with private storage and public factories.
Meters and kilometers construct the same `Length` type. Keep the requested display unit outside the value.
Start with a canonical `float64` value for continuous quantities.
Run the [million-element comparison](performance.md#31-scalar-quantities-in-phase-1) during the first delivery.

Reuse [Std.Time.Duration](../../pascal/std/time.md) for elapsed time. Preserve its exact nanoseconds for time arithmetic.
Parse decimal seconds directly to integer nanoseconds. Round once to the nearest nanosecond with ties to even.
Check the result against the duration range. Test both signs at half a nanosecond and at one and a half nanoseconds.
Preserve `9007199.254740993 s` as exactly `9007199254740993 ns`. A `float64` cannot represent that integer exactly.
Convert to floating-point seconds only where a calculation requires it. Keep absolute timestamps separate.

Numeric [distinct types](../../pascal/language/types/distinct-types.md) preserve their type in arithmetic.
Multiplying two lengths needs a different result type. Use named routines with explicit input and output types.
Keep the [compiler study](dimensions.md) separate from the library.

## 1.2 Build the conversion catalogue

| Quantity | Canonical unit | Initial inputs and outputs |
| --- | --- | --- |
| Length | meter | mm, cm, m, km, international inch, foot and mile |
| Mass | kilogram | mg, g, kg, metric ton and avoirdupois pound |
| Duration | second for SI formulas | ns, ms and s through the time API, min and h through checked scaling |
| Electric current | ampere | µA, mA and A |
| Thermodynamic temperature | kelvin | K, °C and °F with separate difference conversions |
| Amount of substance | mole | µmol, mmol and mol |
| Luminous intensity | candela | cd and mcd |

1. Record each scale factor and offset with its source. Use [NIST conversion factors](https://www.nist.gov/pml/special-publication-811/nist-guide-si-appendix-b-conversion-factors) for customary units.
2. Convert through the canonical unit. Avoid chains of rounded intermediate conversions.
3. Apply [SI prefixes](https://www.bipm.org/en/measurement-units/si-prefixes) before raising units to powers. Apply mass prefixes to the gram.
4. Distinguish exact definitions from the rounded representation. Test large scales, small scales, overflow and loss of precision.
5. Evaluate constant folding for existing pure expressions. Require identical results for constant and runtime inputs.

## 1.3 Add derived quantities

| Group | Quantities | Operations to verify |
| --- | --- | --- |
| Geometry | Area, volume, angle | Length times length, area times length, liters to cubic meters, degrees to radians |
| Motion | Speed, acceleration, frequency | Distance over duration, speed change over duration, cycles per second |
| Mechanics | Density, force, pressure, energy, torque, power | Mass over volume, force over area, energy over duration |
| Electricity | Charge, voltage, resistance, capacitance | Current times duration, voltage over current, charge over voltage, power in mW and MW |
| Chemistry | Molar mass, amount concentration, mass concentration | Mass per mole, moles per volume, mass per volume |

Specify the meaning of negative values per quantity. Reject zero divisors before computing ratios.
Keep angle, dimensionless ratio and cycle count distinct where callers could confuse them.
Keep energy and torque separate even though their dimensions agree.

## 1.4 Separate absolute temperatures and differences

Use the [SI temperature rules](https://www.nist.gov/pml/special-publication-330/sp-330-section-2).
Use `Temperature` for a point and `TemperatureDifference` for an interval.
Subtracting two points yields a difference. Adding a difference to a point yields a point.
Apply offsets only to points. Reject absolute temperatures below zero kelvin in the initial model.
Test 0 °C against 273.15 K and 32 °F. A change of 10 °C equals 10 K or 18 °F.

## 1.5 Read and display values

Keep parsing and formatting separate from calculation. Consider `Std.Units.Text` if callers use them independently.
Start with a decimal number, one separating space and a case-sensitive symbol from a documented table.
Specify decimal points, signs, exponents, Unicode symbols and compound forms such as `km/h` and `m²`.
Distinguish malformed numbers, unknown units, incompatible quantities, ambiguous names and range failures.
Use [Std.Text.Parse](../../pascal/std/text/parse.md) for floating-point inputs. Report zero-based UTF-8 byte offsets.
For a range error without a parser offset, report the start of the numeric token.

## 1.6 Define precision and failure behavior

| Operation | Proposed guarantee | Acceptance case |
| --- | --- | --- |
| Serialize a continuous quantity | Use [RoundTrip](../../pascal/std/text/format.md) in the canonical unit. Read it back without rescaling. | Recover the same finite value, including the sign of zero where allowed. |
| Serialize a duration | Write the exact integer nanosecond count with the symbol `ns`. | Recover adjacent counts above 2⁵³ ns. |
| Convert between units | Apply the [error limits](verification.md#establish-reference-values) to the numeric result before display rounding. | Convert 1001 m to km and back. Allow an absolute error of 2 × 10⁻¹³ m for this case. |
| Display a value | Apply the requested precision after conversion. | For the trip example, allow 4 × 10⁻¹⁵ km/h absolute error. Display `15.0 km/h` at one decimal place. |

Use zero relative tolerance for these two absolute bounds. Set separate bounds for other scales and operations.
Keep display text separate from the lossless format. Test canonical serialization and converted display independently.

Return a typed range error when an external value fits the parser but exceeds the canonical range after scaling.
Reject `1e308 km` and `5e-324 mm`. The latter rounds to zero when converted to meters.
For distance over elapsed time, reject zero and negative durations. Check the quotient range before division.
Test a positive duration of 1 ns with a distance large enough to overflow the quotient.
Follow the [checked arithmetic rules](verification.md#checked-arithmetic) for all conversions.

## 1.7 Acceptance cases

- Verify 1 international mile equals 1609.344 m, 1 cm² equals 0.0001 m² and 1 L equals 0.001 m³.
- Convert 5 km and 1200 s to 15 km/h. Check zero duration and a fractional-second case.
- Verify that a mass passed to a length operation fails during checking and building.
- Reject `kg` when reading a length. Distinguish `mW` from `MW`. Reject unsupported or ambiguous symbols.
- Test canonical values independently of formatted output under the [verification rules](verification.md).

Pass the quantity types, angle convention and precision limits to [phase 2](linear.md).

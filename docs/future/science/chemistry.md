# Phase 9. Chemistry

Use [typed amounts, masses and volumes](units.md). Separate reference data, formula parsing and calculations.
Keep string parsing and data lookup outside repeated numerical operations.

## 9.1 Elements and isotopes

1. Propose `Std.Chemistry.Elements` for lookup by atomic number and case-sensitive symbol.
2. Start with the 118 elements in the [CIAAW standard atomic weights table](https://ciaaw.org/atomic-weights.htm).
3. Preserve the element name, atomic number, symbol and data edition. Distinguish an interval, a value with uncertainty and a missing weight.
4. Propose `Std.Chemistry.Isotopes` for isotope identity, mass number, measured isotope mass and abundance.
5. Use [CIAAW isotopic abundances](https://ciaaw.org/isotopic-abundances.htm) for composition. Require a separate documented source for isotope masses.
6. Follow the [reference data procedure](verification.md#maintain-reference-data). Verify unique symbols, atomic numbers, interval order and abundance bounds.

Keep the mass number separate from the isotope mass. Preserve missing data instead of substituting zero.
Test elements with no standard atomic weight. For interval abundances, verify that the bounds permit a complete composition.

## 9.2 Parse a formula

Propose `Std.Chemistry.Formula` for neutral formulas with element symbols, positive integer counts and nested parentheses.
Return a composition indexed by element. Keep text order separately if a display routine needs it.
Set limits for input length, nesting and total counts. Check integer arithmetic before expanding a group.

| Input | Expected behavior |
| --- | --- |
| `H2O` | Count two hydrogen atoms and one oxygen atom. |
| `CO2` and `Co` | Distinguish carbon dioxide from the symbol for cobalt. |
| `Ca(OH)2` | Count one calcium, two oxygen and two hydrogen atoms. |
| `Al2(SO4)3` | Count two aluminum, three sulfur and twelve oxygen atoms. |
| `H0`, `Xx`, `Ca(OH` | Report the invalid count, unknown element or missing delimiter with its input position. |

Reject unsupported charge, hydrate and isotope notation explicitly. Extend the grammar only with separate examples and ambiguity tests.

## 9.3 Molar mass and solutions

- Use `Std.Chemistry.MolarMass` to combine counts with a selected composition and data edition.
- Distinguish dimensionless relative formula mass from molar mass. Use the molar mass constant from [the constants catalogue](physics.md#71-constants).
- Preserve interval bounds. Apply the [uncertainty rules](statistics.md#63-propagate-measurement-uncertainty) to repeated occurrences of the same element.
- If an input weight is missing, identify the element and require an explicit source before returning a mass.
- Use `Std.Chemistry.Solutions` for amount concentration, mass concentration and dilution with a specified final volume.
- Require positive volumes. Document the conserved quantity and reject incompatible concentration kinds.

Check 0.5 mol in 2 L against 0.25 mol/L and 250 mol/m³.
Verify that dilution preserves the amount of solute under the stated model.
Compare molar mass results with independent calculations from the same data edition.

## 9.4 Stoichiometry

Propose `Std.Chemistry.Stoichiometry` for equations with explicit reactant and product lists.
Construct an element count matrix. Use [exact fractions](numerics.md#51-exact-fractions) to find conserved integer ratios.
Reduce a unique positive ratio to the smallest whole coefficients. Report impossible, ambiguous and out-of-range cases separately.
Check every element count on both sides. Defer charged equations until the parser and solver both support charge conservation.

## 9.5 Acceptance

Verify the catalogue, parser and calculations separately with offline fixtures.
Test nested groups, count overflow, missing values, interval propagation and an equation with more than one independent solution.
Require a reviewable data change report when an edition changes. Keep the SDK usable without a network connection.

## 9.6 Measurements and verification (Windows x86-64)

Phase 9 is implemented with offline reference tables and no network access.

- **Data editions:** [CIAAW standard atomic weights](https://ciaaw.org/atomic-weights.htm) 2021 covers 118 elements (14 intervals, 70 value with uncertainty, 34 missing).
  [CIAAW isotopic abundances](https://ciaaw.org/isotopic-abundances.htm) supplies composition, and [AME2020](https://www-nds.iaea.org/amdc/) supplies masses for 23 curated nuclides.
- **Units and examples:** Public units are `Elements`, `Isotopes`, `Formula`, `MolarMass`, `Solutions`, and `Stoichiometry` with private helper unit `Std.Chemistry.Model`.
  Reference pages live at [chemistry.md](../../pascal/std/chemistry.md) and [stoichiometry.md](../../pascal/std/chemistry/stoichiometry.md).
  The portable example is [reaction_solution.fpas](../../../examples/std/chemistry/reaction_solution.fpas).
- **Tests:** `chemistry-tests` passes `17/17` tests. `Tests.Native.Units.Chemistry` passes `3/3` tests.

### Optimization study

The workload is [chemistry.fpas](../../../benchmarks/std/chemistry/chemistry.fpas) with identical `200/600/1000/200` counts (`checksum=5175853`).

- **Before:** `366.47 ms` session timing and `312.30 ms` initial median, `1,779,010` allocations (`221.42 MB`), `Formula` 119-element array churn (`70.9 MB`), `Rational.Normalize128` (`19,899` calls, `18.91 MB`), and a linear 118-arm `BySymbol` lookup (`78.6 ms` self).
- **Changes:** Added a sparse formula stack, an unboxed `int64` fast path in `Std.Math.Rational`, a 26-bucket ASCII `BySymbol` lookup, and lazy `MolarMass` uncertainty arrays.
  Removed unused `Model.MapUnitError`.
- **After:** `217.72 ms` median, `1,143,870` allocations (`-35.7%`), `113.95 MB` allocated (`-48.5%`, `-107.47 MB`), and `0` leaked bytes.
  `elements` is `3.89x` faster (`26.6 ms`). `formula` is `2.11x` faster (`36.1 ms`). `stoichiometry` is `1.86x` faster (`50.0 ms`).

### Final benchmark results

| Metric | Value |
| --- | --- |
| Quick smoke (`--quick`) | `checksum=2259845` in `1.26 ms` |
| Full checksum | `5175853` |
| 5-pair median (SIMD) | `217.72 ms` |
| 5-pair median (`FPAS_SIMD=scalar`) | `216.41 ms` |
| Phase breakdown | `elements` `26.6 ms`, `formula` `36.1 ms`, `molarmass_solutions` `101.0 ms`, `stoichiometry` `50.0 ms` |
| Profiled `arcNs` share | `7.35%` of `activeNs` |
| Leaked bytes | `0` |

### Open items

- Collect paired Linux x86-64 measurements.
- Expand the curated isotope catalogue beyond 23 nuclides.
- Evaluate charged and hydrate formula extensions.
- Inline `NeumaierStep` and add an `int64` fast path to `Fraction.Negate`.
